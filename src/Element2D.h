#ifndef ELEMENT2D_H
#define ELEMENT2D_H

#include <cmath>
#include <iostream>
#include <vector>

#include "Node2D.h"

struct HeatFlux2D {
    double qx;
    double qy;
};

// 3-node linear triangle (CST). Gradients of the linear shape functions are
// constant over the element, so the conductance matrix has a closed form --
// no Jacobian or quadrature needed.
class Element2D {
   public:
    int n1, n2, n3;
    double conductivity;

    Element2D(int node1, int node2, int node3, double k)
        : n1(node1), n2(node2), n3(node3), conductivity(k) {}

    // b[i]/c[i] are the shape-function gradient coefficients (unscaled by
    // 2*area); signs are self-consistent with area's sign, so node winding
    // order does not affect the final stiffness matrix.
    void computeGradientCoeffs(const std::vector<Node2D>& nodes, double b[3],
                               double c[3]) const {
        const Node2D& p1 = nodes[n1];
        const Node2D& p2 = nodes[n2];
        const Node2D& p3 = nodes[n3];

        b[0] = p2.y - p3.y;
        b[1] = p3.y - p1.y;
        b[2] = p1.y - p2.y;
        c[0] = p3.x - p2.x;
        c[1] = p1.x - p3.x;
        c[2] = p2.x - p1.x;
    }

    double signedArea2(const std::vector<Node2D>& nodes) const {
        const Node2D& p1 = nodes[n1];
        const Node2D& p2 = nodes[n2];
        const Node2D& p3 = nodes[n3];
        return p1.x * (p2.y - p3.y) + p2.x * (p3.y - p1.y) +
               p3.x * (p1.y - p2.y);
    }

    double calculateArea(const std::vector<Node2D>& nodes) const {
        return std::abs(signedArea2(nodes)) / 2.0;
    }

    HeatFlux2D calculateHeatFlux(const std::vector<Node2D>& nodes) const {
        double b[3], c[3];
        computeGradientCoeffs(nodes, b, c);
        double area = calculateArea(nodes);

        double t1 = nodes[n1].temperature;
        double t2 = nodes[n2].temperature;
        double t3 = nodes[n3].temperature;

        double qx = -conductivity * (b[0] * t1 + b[1] * t2 + b[2] * t3) /
                    (2.0 * area);
        double qy = -conductivity * (c[0] * t1 + c[1] * t2 + c[2] * t3) /
                    (2.0 * area);
        return {qx, qy};
    }

    void printInfo(const std::vector<Node2D>& nodes) const {
        HeatFlux2D q = calculateHeatFlux(nodes);
        std::cout << "Element (" << n1 << ", " << n2 << ", " << n3
                  << "), heat flux = (" << q.qx << ", " << q.qy << ") W/m^2"
                  << std::endl;
    }
};

#endif
