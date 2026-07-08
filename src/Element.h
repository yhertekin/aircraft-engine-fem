#ifndef ELEMENT_H
#define ELEMENT_H

#include <iostream>
#include <vector>

#include "Node.h"

class Element {
   public:
    int startNodeIdx;
    int endNodeIdx;
    double conductivity;

    // Uniform per-element source, W/m (line density, unit cross-section
    // convention consistent with `conductivity`).
    double heatGeneration = 0.0;

    // k(T) = conductivity * (1 + kTempCoeff * (Tavg - kRefTemp)); both
    // default to 0 so effectiveConductivity() reproduces plain `conductivity`.
    double kTempCoeff = 0.0;
    double kRefTemp = 0.0;

    // Thermal mass properties, used only by Solver::solveTransient. Both
    // default to 0.0 (deliberately invalid) so transient use requires an
    // explicit opt-in; unused by solveThermal.
    double density = 0.0;       // kg/m^3
    double specificHeat = 0.0;  // J/(kg.K)

    Element(int startIdx, int endIdx, double k)
        : startNodeIdx(startIdx), endNodeIdx(endIdx), conductivity(k) {}

    double calculateLength(const std::vector<Node>& nodes) const {
        return nodes[endNodeIdx].position - nodes[startNodeIdx].position;
    }

    double effectiveConductivity(const std::vector<Node>& nodes) const {
        double Tavg = 0.5 * (nodes[startNodeIdx].temperature +
                             nodes[endNodeIdx].temperature);
        return conductivity * (1.0 + kTempCoeff * (Tavg - kRefTemp));
    }

    double calculateHeatFlux(const std::vector<Node>& nodes) const {
        double length = calculateLength(nodes);
        double tempDifference =
            nodes[startNodeIdx].temperature - nodes[endNodeIdx].temperature;
        return effectiveConductivity(nodes) * tempDifference / length;
    }

    void printInfo(const std::vector<Node>& nodes) const {
        std::cout << "Element from " << nodes[startNodeIdx].position << "m to "
                  << nodes[endNodeIdx].position
                  << "m, heat flux = " << calculateHeatFlux(nodes) << " W/m^2"
                  << std::endl;
    }
};

#endif