#ifndef SOLVER3D_H
#define SOLVER3D_H

#include <Eigen/Sparse>
#include <Eigen/SparseLU>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "Element3D.h"
#include "Node3D.h"

enum class Face { Left, Right, Front, Back, Bottom, Top };
enum class FaceBCType { Dirichlet, Convective };

struct FaceBoundaryCondition {
    Face face;
    // Dirichlet: fixed temperature (Celsius). Convective: ambient temperature.
    double temperature;
    FaceBCType type = FaceBCType::Dirichlet;
    double h = 0.0;  // Convective film coefficient, W/(m^2.K)

    static FaceBoundaryCondition dirichlet(Face f, double T) {
        return FaceBoundaryCondition{f, T, FaceBCType::Dirichlet, 0.0};
    }
    static FaceBoundaryCondition convective(Face f, double tAmbient,
                                            double hCoeff) {
        return FaceBoundaryCondition{f, tAmbient, FaceBCType::Convective,
                                     hCoeff};
    }
};

struct SolveInfo3D {
    bool converged;
    int iterations;
    double finalDeltaT;
};

class Solver3D {
   public:
    static SolveInfo3D solveThermal3D(
        std::vector<Node3D>& nodes, const std::vector<Element3D>& elements,
        const std::vector<int>& leftNodes,
        const std::vector<int>& rightNodes,
        const std::vector<int>& frontNodes,
        const std::vector<int>& backNodes,
        const std::vector<int>& bottomNodes,
        const std::vector<int>& topNodes,
        const std::vector<std::array<int, 3>>& leftTris,
        const std::vector<std::array<int, 3>>& rightTris,
        const std::vector<std::array<int, 3>>& frontTris,
        const std::vector<std::array<int, 3>>& backTris,
        const std::vector<std::array<int, 3>>& bottomTris,
        const std::vector<std::array<int, 3>>& topTris,
        const std::vector<FaceBoundaryCondition>& faceBCs) {
        validate(nodes, elements, faceBCs);

        int numNodes = static_cast<int>(nodes.size());

        auto faceNodeList = [&](Face f) -> const std::vector<int>& {
            switch (f) {
                case Face::Left: return leftNodes;
                case Face::Right: return rightNodes;
                case Face::Front: return frontNodes;
                case Face::Back: return backNodes;
                case Face::Bottom: return bottomNodes;
                case Face::Top: return topNodes;
            }
            return leftNodes;  // unreachable
        };
        auto faceTriList =
            [&](Face f) -> const std::vector<std::array<int, 3>>& {
            switch (f) {
                case Face::Left: return leftTris;
                case Face::Right: return rightTris;
                case Face::Front: return frontTris;
                case Face::Back: return backTris;
                case Face::Bottom: return bottomTris;
                case Face::Top: return topTris;
            }
            return leftTris;  // unreachable
        };

        // Dirichlet precedence at shared edges/corners: Left/Right (x-normal)
        // > Front/Back (y-normal) > Bottom/Top (z-normal). Applied as 3
        // passes, each skipping any node already claimed by an earlier
        // (higher-priority) pass -- direct 3-tier generalization of
        // Solver2D's 2-tier Left/Right-beats-Top/Bottom rule.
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

        for (const auto& bc : faceBCs) {
            if (bc.type == FaceBCType::Dirichlet &&
                (bc.face == Face::Left || bc.face == Face::Right)) {
                applyDirichlet(faceNodeList(bc.face), bc.temperature);
            }
        }
        for (const auto& bc : faceBCs) {
            if (bc.type == FaceBCType::Dirichlet &&
                (bc.face == Face::Front || bc.face == Face::Back)) {
                applyDirichlet(faceNodeList(bc.face), bc.temperature);
            }
        }
        for (const auto& bc : faceBCs) {
            if (bc.type == FaceBCType::Dirichlet &&
                (bc.face == Face::Bottom || bc.face == Face::Top)) {
                applyDirichlet(faceNodeList(bc.face), bc.temperature);
            }
        }

        std::vector<Eigen::Triplet<double>> triplets;
        triplets.reserve(elements.size() * 16 + numNodes);
        Eigen::VectorXd Q = Eigen::VectorXd::Zero(numNodes);

        for (const auto& el : elements) {
            double b[4], c[4], d[4];
            el.computeGradientCoeffs(nodes, b, c, d);
            double volume = el.calculateVolume(nodes);
            if (volume <= 0.0) {
                throw std::domain_error(
                    "Solver3D error: element (" + std::to_string(el.n1) +
                    ", " + std::to_string(el.n2) + ", " +
                    std::to_string(el.n3) + ", " + std::to_string(el.n4) +
                    ") has non-positive volume, got " +
                    std::to_string(volume) + ".");
            }

            int idx[4] = {el.n1, el.n2, el.n3, el.n4};
            double factor = el.conductivity / (36.0 * volume);

            // Skip stamping into any row belonging to a Dirichlet node --
            // same discipline as 1D/2D, generalized to a dense 4x4 local
            // matrix.
            for (int p = 0; p < 4; ++p) {
                if (isDirichlet[idx[p]]) continue;
                for (int q = 0; q < 4; ++q) {
                    double kpq =
                        factor * (b[p] * b[q] + c[p] * c[q] + d[p] * d[q]);
                    triplets.emplace_back(idx[p], idx[q], kpq);
                }
            }
        }

        auto stampConvectiveFace =
            [&](const std::vector<std::array<int, 3>>& tris, double h,
               double tAmbient) {
                for (const auto& tri : tris) {
                    int p = tri[0], q = tri[1], r = tri[2];
                    double ux = nodes[q].x - nodes[p].x;
                    double uy = nodes[q].y - nodes[p].y;
                    double uz = nodes[q].z - nodes[p].z;
                    double vx = nodes[r].x - nodes[p].x;
                    double vy = nodes[r].y - nodes[p].y;
                    double vz = nodes[r].z - nodes[p].z;
                    // Triangle area via half the cross-product magnitude.
                    double cx = uy * vz - uz * vy;
                    double cy = uz * vx - ux * vz;
                    double cz = ux * vy - uy * vx;
                    double area =
                        0.5 * std::sqrt(cx * cx + cy * cy + cz * cz);
                    double third = h * area / 3.0;

                    // Corner shared with a Dirichlet face: skip, mirroring
                    // 2D's convective-segment guard -- setFromTriplets sums
                    // duplicates, so an unguarded stamp here would corrupt
                    // the identity-row Dirichlet stamp instead of being
                    // superseded by it.
                    int verts[3] = {p, q, r};
                    for (int v : verts) {
                        if (isDirichlet[v]) continue;
                        triplets.emplace_back(v, v, third);
                        Q(v) += third * tAmbient;
                    }
                }
            };

        for (const auto& bc : faceBCs) {
            if (bc.type == FaceBCType::Convective) {
                stampConvectiveFace(faceTriList(bc.face), bc.h,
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
                "Solver3D error: sparse factorization failed (matrix may be "
                "singular -- check that boundary conditions fully constrain "
                "the domain).");
        }

        Eigen::VectorXd T = solver.solve(Q);
        if (solver.info() != Eigen::Success) {
            throw std::runtime_error("Solver3D error: sparse solve failed.");
        }

        for (int i = 0; i < numNodes; ++i) {
            nodes[i].temperature = T(i);
        }

        return {true, 1, 0.0};
    }

   private:
    static void validate(const std::vector<Node3D>& nodes,
                         const std::vector<Element3D>& elements,
                         const std::vector<FaceBoundaryCondition>& faceBCs) {
        if (nodes.empty()) {
            throw std::invalid_argument("Solver3D error: node list is empty");
        }
        if (elements.empty()) {
            throw std::invalid_argument(
                "Solver3D error: element list is empty");
        }
        if (faceBCs.empty()) {
            throw std::invalid_argument(
                "Solver3D error: at least one face boundary condition is "
                "required");
        }

        int numNodes = static_cast<int>(nodes.size());

        for (const auto& bc : faceBCs) {
            if (bc.type == FaceBCType::Convective && bc.h <= 0.0) {
                throw std::invalid_argument(
                    "Solver3D error: convective boundary condition requires "
                    "a positive film coefficient h.");
            }
        }

        for (size_t i = 0; i < faceBCs.size(); ++i) {
            for (size_t j = i + 1; j < faceBCs.size(); ++j) {
                if (faceBCs[i].face == faceBCs[j].face) {
                    throw std::invalid_argument(
                        "Solver3D error: duplicate boundary condition on the "
                        "same face; each face may have at most one boundary "
                        "condition.");
                }
            }
        }

        for (const auto& el : elements) {
            if (el.n1 < 0 || el.n1 >= numNodes || el.n2 < 0 ||
                el.n2 >= numNodes || el.n3 < 0 || el.n3 >= numNodes ||
                el.n4 < 0 || el.n4 >= numNodes) {
                throw std::out_of_range(
                    "Solver3D error: element references invalid node "
                    "index.");
            }
        }
    }
};

#endif
