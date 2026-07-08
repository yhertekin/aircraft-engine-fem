#ifndef SOLVER2D_H
#define SOLVER2D_H

#include <Eigen/Sparse>
#include <Eigen/SparseLU>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "Element2D.h"
#include "Node2D.h"

enum class Side { Left, Right, Top, Bottom };
enum class EdgeBCType { Dirichlet, Convective };

struct EdgeBoundaryCondition {
    Side side;
    // Dirichlet: fixed temperature (Celsius). Convective: ambient temperature.
    double temperature;
    EdgeBCType type = EdgeBCType::Dirichlet;
    double h = 0.0;  // Convective film coefficient, W/(m^2.K)

    static EdgeBoundaryCondition dirichlet(Side s, double T) {
        return EdgeBoundaryCondition{s, T, EdgeBCType::Dirichlet, 0.0};
    }
    static EdgeBoundaryCondition convective(Side s, double tAmbient,
                                            double hCoeff) {
        return EdgeBoundaryCondition{s, tAmbient, EdgeBCType::Convective,
                                     hCoeff};
    }
};

struct SolveInfo2D {
    bool converged;
    int iterations;
    double finalDeltaT;
};

class Solver2D {
   public:
    static SolveInfo2D solveThermal2D(
        std::vector<Node2D>& nodes, const std::vector<Element2D>& elements,
        const std::vector<int>& leftNodes,
        const std::vector<int>& rightNodes,
        const std::vector<int>& topNodes,
        const std::vector<int>& bottomNodes,
        const std::vector<EdgeBoundaryCondition>& edgeBCs) {
        validate(nodes, elements, edgeBCs);

        int numNodes = static_cast<int>(nodes.size());

        auto sideNodeList = [&](Side s) -> const std::vector<int>& {
            switch (s) {
                case Side::Left: return leftNodes;
                case Side::Right: return rightNodes;
                case Side::Top: return topNodes;
                case Side::Bottom: return bottomNodes;
            }
            return leftNodes;  // unreachable
        };

        // Dirichlet precedence at shared corners: vertical edges (Left/Right)
        // win over horizontal edges (Top/Bottom). Implemented by applying
        // vertical Dirichlet BCs first and never overwriting an
        // already-claimed node in the second (horizontal) pass.
        std::vector<bool> isDirichlet(numNodes, false);
        std::vector<double> dirichletValue(numNodes, 0.0);

        auto applyDirichlet = [&](const std::vector<int>& list,
                                  double value) {
            for (int idx : list) {
                if (!isDirichlet[idx]) {
                    isDirichlet[idx] = true;
                    dirichletValue[idx] = value;
                }
            }
        };

        for (const auto& bc : edgeBCs) {
            if (bc.type == EdgeBCType::Dirichlet &&
                (bc.side == Side::Left || bc.side == Side::Right)) {
                applyDirichlet(sideNodeList(bc.side), bc.temperature);
            }
        }
        for (const auto& bc : edgeBCs) {
            if (bc.type == EdgeBCType::Dirichlet &&
                (bc.side == Side::Top || bc.side == Side::Bottom)) {
                applyDirichlet(sideNodeList(bc.side), bc.temperature);
            }
        }

        std::vector<Eigen::Triplet<double>> triplets;
        triplets.reserve(elements.size() * 9 + numNodes);
        Eigen::VectorXd Q = Eigen::VectorXd::Zero(numNodes);

        for (const auto& el : elements) {
            double b[3], c[3];
            el.computeGradientCoeffs(nodes, b, c);
            double area = el.calculateArea(nodes);
            if (area <= 0.0) {
                throw std::domain_error(
                    "Solver2D error: element (" + std::to_string(el.n1) +
                    ", " + std::to_string(el.n2) + ", " +
                    std::to_string(el.n3) +
                    ") has non-positive area, got " + std::to_string(area) +
                    ".");
            }

            int idx[3] = {el.n1, el.n2, el.n3};
            double factor = el.conductivity / (4.0 * area);

            // Skip stamping into any row belonging to a Dirichlet node --
            // mirrors the 1D solver's "zero the row, keep the column"
            // discipline, generalized from a 2-node local stamp to a dense
            // 3x3 one. This is what the isDirichlet guard below (for
            // convective segments) must also respect at shared corners.
            for (int p = 0; p < 3; ++p) {
                if (isDirichlet[idx[p]]) continue;
                for (int q = 0; q < 3; ++q) {
                    double kpq = factor * (b[p] * b[q] + c[p] * c[q]);
                    triplets.emplace_back(idx[p], idx[q], kpq);
                }
            }
        }

        auto stampConvectiveSide = [&](const std::vector<int>& sideNodes,
                                       double h, double tAmbient) {
            for (size_t k = 0; k + 1 < sideNodes.size(); ++k) {
                int p = sideNodes[k];
                int q = sideNodes[k + 1];
                double dx = nodes[q].x - nodes[p].x;
                double dy = nodes[q].y - nodes[p].y;
                double ds = std::sqrt(dx * dx + dy * dy);
                double half = h * ds / 2.0;

                // Corner shared with a Dirichlet edge: skip here too, or the
                // sparse assembly would sum this on top of the identity-row
                // stamp below instead of being cleanly superseded by it.
                if (!isDirichlet[p]) {
                    triplets.emplace_back(p, p, half);
                    Q(p) += half * tAmbient;
                }
                if (!isDirichlet[q]) {
                    triplets.emplace_back(q, q, half);
                    Q(q) += half * tAmbient;
                }
            }
        };

        for (const auto& bc : edgeBCs) {
            if (bc.type == EdgeBCType::Convective) {
                stampConvectiveSide(sideNodeList(bc.side), bc.h,
                                    bc.temperature);
            }
        }

        for (int i = 0; i < numNodes; ++i) {
            if (!isDirichlet[i]) continue;
            triplets.emplace_back(i, i, 1.0);
            Q(i) = dirichletValue[i];
        }

        Eigen::SparseMatrix<double> K(numNodes, numNodes);
        K.setFromTriplets(triplets.begin(), triplets.end());
        K.makeCompressed();

        Eigen::SparseLU<Eigen::SparseMatrix<double>> solver;
        solver.analyzePattern(K);
        solver.factorize(K);
        if (solver.info() != Eigen::Success) {
            throw std::runtime_error(
                "Solver2D error: sparse factorization failed (matrix may be "
                "singular -- check that boundary conditions fully constrain "
                "the domain).");
        }

        Eigen::VectorXd T = solver.solve(Q);
        if (solver.info() != Eigen::Success) {
            throw std::runtime_error("Solver2D error: sparse solve failed.");
        }

        for (int i = 0; i < numNodes; ++i) {
            nodes[i].temperature = T(i);
        }

        return {true, 1, 0.0};
    }

   private:
    static void validate(const std::vector<Node2D>& nodes,
                         const std::vector<Element2D>& elements,
                         const std::vector<EdgeBoundaryCondition>& edgeBCs) {
        if (nodes.empty()) {
            throw std::invalid_argument("Solver2D error: node list is empty");
        }
        if (elements.empty()) {
            throw std::invalid_argument(
                "Solver2D error: element list is empty");
        }
        if (edgeBCs.empty()) {
            throw std::invalid_argument(
                "Solver2D error: at least one edge boundary condition is "
                "required");
        }

        int numNodes = static_cast<int>(nodes.size());

        for (const auto& bc : edgeBCs) {
            if (bc.type == EdgeBCType::Convective && bc.h <= 0.0) {
                throw std::invalid_argument(
                    "Solver2D error: convective boundary condition requires "
                    "a positive film coefficient h.");
            }
        }

        for (size_t i = 0; i < edgeBCs.size(); ++i) {
            for (size_t j = i + 1; j < edgeBCs.size(); ++j) {
                if (edgeBCs[i].side == edgeBCs[j].side) {
                    throw std::invalid_argument(
                        "Solver2D error: duplicate boundary condition on the "
                        "same side; each side may have at most one boundary "
                        "condition.");
                }
            }
        }

        for (const auto& el : elements) {
            if (el.n1 < 0 || el.n1 >= numNodes || el.n2 < 0 ||
                el.n2 >= numNodes || el.n3 < 0 || el.n3 >= numNodes) {
                throw std::out_of_range(
                    "Solver2D error: element references invalid node "
                    "index.");
            }
        }
    }
};

#endif
