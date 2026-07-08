#ifndef SOLVER_H
#define SOLVER_H

#include <Eigen/Sparse>
#include <Eigen/SparseLU>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "Element.h"
#include "Node.h"

enum class BCType { Dirichlet, Convective, Radiative };

struct BoundaryCondition {
    int nodeIndex;
    // Dirichlet: fixed temperature (Celsius).
    // Convective/Radiative: ambient temperature (Celsius).
    double temperature;
    BCType type = BCType::Dirichlet;
    double h = 0.0;           // Convective film coefficient, W/(m^2.K)
    double emissivity = 0.0;  // Radiative emissivity, (0, 1]

    static BoundaryCondition dirichlet(int idx, double T) {
        return BoundaryCondition{idx, T, BCType::Dirichlet, 0.0, 0.0};
    }
    static BoundaryCondition convective(int idx, double tAmbient,
                                        double hCoeff) {
        return BoundaryCondition{idx, tAmbient, BCType::Convective, hCoeff,
                                 0.0};
    }
    static BoundaryCondition radiative(int idx, double tAmbient, double eps) {
        return BoundaryCondition{idx, tAmbient, BCType::Radiative, 0.0, eps};
    }
};

struct SolveInfo {
    bool converged;
    int iterations;
    double finalDeltaT;
};

struct TransientResult {
    SolveInfo info;  // convergence stats for the last time step
    std::vector<double> times;  // size numSteps+1, times[0] == 0.0
    std::vector<std::vector<double>>
        temperatureHistory;  // size numSteps+1, each row size numNodes
};

class Solver {
   public:
    static SolveInfo solveThermal(std::vector<Node>& nodes,
                                  std::vector<Element>& elements,
                                  const std::vector<BoundaryCondition>& bcs,
                                  double tolerance = 1e-6,
                                  int maxIterations = 50) {
        validate(nodes, elements, bcs);

        bool nonlinear = isNonlinear(elements, bcs);

        if (!nonlinear) {
            assembleAndSolveOnce(nodes, elements, bcs);
            return {true, 1, 0.0};
        }

        Eigen::VectorXd prev(nodes.size());
        for (int iter = 1; iter <= maxIterations; ++iter) {
            for (size_t i = 0; i < nodes.size(); ++i) {
                prev(static_cast<int>(i)) = nodes[i].temperature;
            }

            assembleAndSolveOnce(nodes, elements, bcs);

            double deltaT = 0.0;
            for (size_t i = 0; i < nodes.size(); ++i) {
                deltaT = std::max(
                    deltaT, std::abs(nodes[i].temperature - prev(static_cast<int>(i))));
            }

            if (deltaT < tolerance) {
                return {true, iter, deltaT};
            }
            if (iter == maxIterations) {
                throw std::runtime_error(
                    "Solver error: nonlinear iteration failed to converge "
                    "after " +
                    std::to_string(maxIterations) +
                    " iterations (last change: " + std::to_string(deltaT) +
                    ").");
            }
        }

        // Unreachable, but keeps compilers happy about a missing return.
        throw std::runtime_error("Solver error: unexpected iteration exit.");
    }

    // Backward-Euler time integration. `nodes[].temperature` on entry is used
    // as the initial condition T^0 (in addition to seeding any inner Picard
    // iteration, as in solveThermal), and is mutated in place to T^numSteps
    // on return.
    static TransientResult solveTransient(
        std::vector<Node>& nodes, std::vector<Element>& elements,
        const std::vector<BoundaryCondition>& bcs, double dt, int numSteps,
        double tolerance = 1e-6, int maxIterations = 50) {
        validate(nodes, elements, bcs);
        validateTransient(elements, dt, numSteps);

        bool nonlinear = isNonlinear(elements, bcs);
        Eigen::VectorXd capacitanceDiag =
            computeLumpedCapacitance(nodes, elements, bcs);
        int numNodes = static_cast<int>(nodes.size());

        TransientResult result;
        result.times.reserve(numSteps + 1);
        result.temperatureHistory.reserve(numSteps + 1);

        auto recordSnapshot = [&](double t) {
            std::vector<double> snapshot(numNodes);
            for (int i = 0; i < numNodes; ++i) {
                snapshot[i] = nodes[i].temperature;
            }
            result.times.push_back(t);
            result.temperatureHistory.push_back(std::move(snapshot));
        };
        recordSnapshot(0.0);

        Eigen::VectorXd Tn(numNodes);
        SolveInfo lastStepInfo{true, 1, 0.0};

        for (int step = 1; step <= numSteps; ++step) {
            // Frozen at the start of this step; the C/dt*T^n term must use
            // this, never an evolving Picard sub-iterate below, or the
            // integration silently solves the wrong ODE.
            for (int i = 0; i < numNodes; ++i) Tn(i) = nodes[i].temperature;

            if (!nonlinear) {
                assembleAndSolveOnce(nodes, elements, bcs, &capacitanceDiag,
                                     dt, &Tn);
                lastStepInfo = {true, 1, 0.0};
            } else {
                Eigen::VectorXd prevSubIter(numNodes);
                for (int iter = 1; iter <= maxIterations; ++iter) {
                    for (int i = 0; i < numNodes; ++i) {
                        prevSubIter(i) = nodes[i].temperature;
                    }

                    assembleAndSolveOnce(nodes, elements, bcs,
                                         &capacitanceDiag, dt, &Tn);

                    double deltaT = 0.0;
                    for (int i = 0; i < numNodes; ++i) {
                        deltaT = std::max(
                            deltaT,
                            std::abs(nodes[i].temperature - prevSubIter(i)));
                    }

                    if (deltaT < tolerance) {
                        lastStepInfo = {true, iter, deltaT};
                        break;
                    }
                    if (iter == maxIterations) {
                        throw std::runtime_error(
                            "Solver error: nonlinear iteration failed to "
                            "converge at time step " +
                            std::to_string(step) + " (t=" +
                            std::to_string(step * dt) + ") after " +
                            std::to_string(maxIterations) +
                            " iterations (last change: " +
                            std::to_string(deltaT) + ").");
                    }
                }
            }

            recordSnapshot(step * dt);
        }

        result.info = lastStepInfo;
        return result;
    }

   private:
    static constexpr double kStefanBoltzmann = 5.670374419e-8;  // W/(m^2.K^4)
    static constexpr double kCelsiusToKelvin = 273.15;

    static void validate(const std::vector<Node>& nodes,
                         const std::vector<Element>& elements,
                         const std::vector<BoundaryCondition>& bcs) {
        if (nodes.empty()) {
            throw std::invalid_argument("Solver error: node list is empty");
        }
        if (elements.empty()) {
            throw std::invalid_argument("Solver error: element list is empty");
        }
        if (bcs.size() < 2) {
            throw std::invalid_argument(
                "Solver error: at least 2 boundary conditions required");
        }

        int numNodes = static_cast<int>(nodes.size());

        for (const auto& bc : bcs) {
            if (bc.nodeIndex < 0 || bc.nodeIndex >= numNodes) {
                throw std::out_of_range(
                    "Solver error: boundary condition node index " +
                    std::to_string(bc.nodeIndex) + " is out of range (0 to " +
                    std::to_string(numNodes - 1) + ").");
            }
            if (bc.type == BCType::Convective && bc.h <= 0.0) {
                throw std::invalid_argument(
                    "Solver error: convective boundary condition on node " +
                    std::to_string(bc.nodeIndex) +
                    " requires a positive film coefficient h.");
            }
            if (bc.type == BCType::Radiative &&
                (bc.emissivity <= 0.0 || bc.emissivity > 1.0)) {
                throw std::invalid_argument(
                    "Solver error: radiative boundary condition on node " +
                    std::to_string(bc.nodeIndex) +
                    " requires emissivity in (0, 1].");
            }
        }

        for (size_t i = 0; i < bcs.size(); ++i) {
            for (size_t j = i + 1; j < bcs.size(); ++j) {
                if (bcs[i].nodeIndex == bcs[j].nodeIndex) {
                    throw std::invalid_argument(
                        "Solver error: duplicate boundary condition on node "
                        "index " +
                        std::to_string(bcs[i].nodeIndex) +
                        "; boundary conditions must target distinct nodes.");
                }
            }
        }

        for (const auto& element : elements) {
            if (element.startNodeIdx < 0 || element.startNodeIdx >= numNodes ||
                element.endNodeIdx < 0 || element.endNodeIdx >= numNodes) {
                throw std::out_of_range(
                    "Solver error: element references invalid node index.");
            }

            double L = element.calculateLength(nodes);
            if (L <= 0.0) {
                throw std::domain_error(
                    "Solver error: element length must be positive, got " +
                    std::to_string(L) + ".");
            }
        }
    }

    static void validateTransient(const std::vector<Element>& elements,
                                  double dt, int numSteps) {
        if (dt <= 0.0) {
            throw std::invalid_argument(
                "Solver error: transient time step dt must be positive, got " +
                std::to_string(dt) + ".");
        }
        if (numSteps < 1) {
            throw std::invalid_argument(
                "Solver error: numSteps must be at least 1, got " +
                std::to_string(numSteps) + ".");
        }
        for (const auto& element : elements) {
            if (element.density <= 0.0 || element.specificHeat <= 0.0) {
                throw std::invalid_argument(
                    "Solver error: transient analysis requires every element "
                    "to have positive density and specificHeat (got "
                    "density=" +
                    std::to_string(element.density) +
                    ", specificHeat=" + std::to_string(element.specificHeat) +
                    ").");
            }
        }
    }

    static Eigen::VectorXd computeLumpedCapacitance(
        const std::vector<Node>& nodes, const std::vector<Element>& elements,
        const std::vector<BoundaryCondition>& bcs) {
        int numNodes = static_cast<int>(nodes.size());
        std::vector<bool> isDirichlet(numNodes, false);
        for (const auto& bc : bcs) {
            if (bc.type == BCType::Dirichlet) {
                isDirichlet[bc.nodeIndex] = true;
            }
        }

        Eigen::VectorXd capacitanceDiag = Eigen::VectorXd::Zero(numNodes);
        for (const auto& element : elements) {
            double L = element.calculateLength(nodes);
            double halfC = element.density * element.specificHeat * L / 2.0;
            int i = element.startNodeIdx;
            int j = element.endNodeIdx;
            if (!isDirichlet[i]) capacitanceDiag(i) += halfC;
            if (!isDirichlet[j]) capacitanceDiag(j) += halfC;
        }
        return capacitanceDiag;
    }

    static bool isNonlinear(const std::vector<Element>& elements,
                            const std::vector<BoundaryCondition>& bcs) {
        for (const auto& element : elements) {
            if (element.kTempCoeff != 0.0) return true;
        }
        for (const auto& bc : bcs) {
            if (bc.type == BCType::Radiative) return true;
        }
        return false;
    }

    // Assembles K/Q from the current nodal temperatures (used to linearize
    // k(T) and the radiative term for this pass) and solves in place. When
    // capacitanceDiag is non-null, also adds the backward-Euler transient
    // term C/dt on the diagonal and C/dt*previousStepTemps on the RHS (Tn,
    // the state at the start of the current time step — must stay fixed
    // across any inner Picard sub-iterations for that step).
    static void assembleAndSolveOnce(
        std::vector<Node>& nodes, const std::vector<Element>& elements,
        const std::vector<BoundaryCondition>& bcs,
        const Eigen::VectorXd* capacitanceDiag = nullptr, double dt = 0.0,
        const Eigen::VectorXd* previousStepTemps = nullptr) {
        int numNodes = static_cast<int>(nodes.size());

        std::vector<bool> isDirichlet(numNodes, false);
        for (const auto& bc : bcs) {
            if (bc.type == BCType::Dirichlet) {
                isDirichlet[bc.nodeIndex] = true;
            }
        }

        std::vector<Eigen::Triplet<double>> triplets;
        triplets.reserve(elements.size() * 4 + bcs.size());
        Eigen::VectorXd Q = Eigen::VectorXd::Zero(numNodes);

        for (const auto& element : elements) {
            double L = element.calculateLength(nodes);
            double localK = element.effectiveConductivity(nodes) / L;
            if (localK <= 0.0) {
                throw std::domain_error(
                    "Solver error: element effective conductivity became "
                    "non-positive during the nonlinear solve.");
            }

            int i = element.startNodeIdx;
            int j = element.endNodeIdx;

            if (!isDirichlet[i]) {
                triplets.emplace_back(i, i, localK);
                triplets.emplace_back(i, j, -localK);
            }
            if (!isDirichlet[j]) {
                triplets.emplace_back(j, j, localK);
                triplets.emplace_back(j, i, -localK);
            }

            double load = element.heatGeneration * L / 2.0;
            if (!isDirichlet[i]) Q(i) += load;
            if (!isDirichlet[j]) Q(j) += load;
        }

        for (const auto& bc : bcs) {
            int idx = bc.nodeIndex;
            if (bc.type == BCType::Convective) {
                triplets.emplace_back(idx, idx, bc.h);
                Q(idx) += bc.h * bc.temperature;
            } else if (bc.type == BCType::Radiative) {
                // T^4 - Tamb^4 = (T-Tamb)(T+Tamb)(T^2+Tamb^2); h_rad is the
                // equivalent film coefficient linearized about this pass's
                // previous nodal temperature. Stefan-Boltzmann requires
                // absolute (Kelvin) temperature even though the rest of this
                // codebase works in Celsius throughout.
                double tNodeK = nodes[idx].temperature + kCelsiusToKelvin;
                double tAmbK = bc.temperature + kCelsiusToKelvin;
                double hRad = bc.emissivity * kStefanBoltzmann *
                             (tNodeK * tNodeK + tAmbK * tAmbK) *
                             (tNodeK + tAmbK);
                triplets.emplace_back(idx, idx, hRad);
                Q(idx) += hRad * bc.temperature;
            }
        }

        if (capacitanceDiag != nullptr) {
            for (int i = 0; i < numNodes; ++i) {
                if (isDirichlet[i]) continue;
                double cOverDt = (*capacitanceDiag)(i) / dt;
                triplets.emplace_back(i, i, cOverDt);
                Q(i) += cOverDt * (*previousStepTemps)(i);
            }
        }

        for (const auto& bc : bcs) {
            if (bc.type == BCType::Dirichlet) {
                triplets.emplace_back(bc.nodeIndex, bc.nodeIndex, 1.0);
                Q(bc.nodeIndex) = bc.temperature;
            }
        }

        Eigen::SparseMatrix<double> K(numNodes, numNodes);
        K.setFromTriplets(triplets.begin(), triplets.end());
        K.makeCompressed();

        Eigen::SparseLU<Eigen::SparseMatrix<double>> solver;
        solver.analyzePattern(K);
        solver.factorize(K);
        if (solver.info() != Eigen::Success) {
            throw std::runtime_error(
                "Solver error: sparse factorization failed (matrix may be "
                "singular).");
        }

        Eigen::VectorXd T = solver.solve(Q);
        if (solver.info() != Eigen::Success) {
            throw std::runtime_error("Solver error: sparse solve failed.");
        }

        for (int i = 0; i < numNodes; ++i) {
            nodes[i].temperature = T(i);
        }
    }
};

#endif
