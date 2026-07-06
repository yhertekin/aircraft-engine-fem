#ifndef SOLVER_H
#define SOLVER_H

#include <Eigen/Dense>
#include <stdexcept>
#include <string>
#include <vector>

#include "Element.h"
#include "Node.h"

struct BoundaryCondition {
    int nodeIndex;
    double temperature;
};

class Solver {
   public:
    static void solveThermal(std::vector<Node>& nodes,
                             std::vector<Element>& elements,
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

        int numNodes = nodes.size();

        for (const auto& bc : bcs) {
            if (bc.nodeIndex < 0 || bc.nodeIndex >= numNodes) {
                throw std::out_of_range(
                    "Solver error: boundary condition node index " +
                    std::to_string(bc.nodeIndex) + " is out of range (0 to " +
                    std::to_string(numNodes - 1) + ").");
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

        Eigen::MatrixXd K = Eigen::MatrixXd::Zero(numNodes, numNodes);
        Eigen::VectorXd Q = Eigen::VectorXd::Zero(numNodes);

        for (auto& element : elements) {
            double L = element.calculateLength(nodes);
            double localK = element.conductivity / L;

            int i = element.startNodeIdx;
            int j = element.endNodeIdx;

            K(i, i) += localK;
            K(i, j) -= localK;
            K(j, i) -= localK;
            K(j, j) += localK;
        }

        for (const auto& bc : bcs) {
            int idx = bc.nodeIndex;
            K.row(idx).setZero();
            K(idx, idx) = 1.0;
            Q(idx) = bc.temperature;
        }

        Eigen::VectorXd T = K.colPivHouseholderQr().solve(Q);

        for (int i = 0; i < numNodes; ++i) {
            nodes[i].temperature = T(i);
        }
    }
};

#endif