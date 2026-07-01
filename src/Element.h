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

    Element(int startIdx, int endIdx, double k)
        : startNodeIdx(startIdx), endNodeIdx(endIdx), conductivity(k) {}

    double calculateLength(const std::vector<Node>& nodes) const {
        return nodes[endNodeIdx].position - nodes[startNodeIdx].position;
    }

    double calculateHeatFlux(const std::vector<Node>& nodes) const {
        double length = calculateLength(nodes);
        double tempDifference =
            nodes[startNodeIdx].temperature - nodes[endNodeIdx].temperature;
        return conductivity * tempDifference / length;
    }

    void printInfo(const std::vector<Node>& nodes) const {
        std::cout << "Element from " << nodes[startNodeIdx].position << "m to "
                  << nodes[endNodeIdx].position
                  << "m, heat flux = " << calculateHeatFlux(nodes) << " W/m^2"
                  << std::endl;
    }
};

#endif