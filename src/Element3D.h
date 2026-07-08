#ifndef ELEMENT3D_H
#define ELEMENT3D_H

#include <cmath>
#include <iostream>
#include <vector>

#include "Node3D.h"

struct HeatFlux3D {
    double qx;
    double qy;
    double qz;
};

// 4-node linear tetrahedron (Tet4). Gradients of the linear shape functions
// are constant over the element, so the conductance matrix has a closed
// form -- no Jacobian or quadrature needed (the 3D generalization of
// Element2D's triangle).
class Element3D {
   public:
    int n1, n2, n3, n4;
    double conductivity;

    Element3D(int node1, int node2, int node3, int node4, double k)
        : n1(node1), n2(node2), n3(node3), n4(node4), conductivity(k) {}

    static double det3(double a, double b, double c, double d, double e,
                       double f, double g, double h, double i) {
        return a * (e * i - f * h) - b * (d * i - f * g) +
               c * (d * h - e * g);
    }

    // b[i]/c[i]/d[i] are the shape-function gradient coefficients (unscaled
    // by 6*volume); signs are self-consistent with volume's sign (via the
    // cofactor expansion), so node winding order does not affect the final
    // stiffness matrix.
    void computeGradientCoeffs(const std::vector<Node3D>& nodes, double b[4],
                               double c[4], double d[4]) const {
        int idx[4] = {n1, n2, n3, n4};
        double x[4], y[4], z[4];
        for (int i = 0; i < 4; ++i) {
            x[i] = nodes[idx[i]].x;
            y[i] = nodes[idx[i]].y;
            z[i] = nodes[idx[i]].z;
        }

        for (int i = 0; i < 4; ++i) {
            int o[3];
            int k = 0;
            for (int j = 0; j < 4; ++j) {
                if (j != i) o[k++] = j;
            }
            double sign = (i % 2 == 0) ? -1.0 : 1.0;
            b[i] = sign * det3(1, y[o[0]], z[o[0]], 1, y[o[1]], z[o[1]], 1,
                               y[o[2]], z[o[2]]);
            c[i] = -sign * det3(1, x[o[0]], z[o[0]], 1, x[o[1]], z[o[1]], 1,
                                x[o[2]], z[o[2]]);
            d[i] = sign * det3(1, x[o[0]], y[o[0]], 1, x[o[1]], y[o[1]], 1,
                               x[o[2]], y[o[2]]);
        }
    }

    double signedVolume6(const std::vector<Node3D>& nodes) const {
        int idx[4] = {n1, n2, n3, n4};
        double x[4], y[4], z[4];
        for (int i = 0; i < 4; ++i) {
            x[i] = nodes[idx[i]].x;
            y[i] = nodes[idx[i]].y;
            z[i] = nodes[idx[i]].z;
        }
        double v1x = x[1] - x[0], v1y = y[1] - y[0], v1z = z[1] - z[0];
        double v2x = x[2] - x[0], v2y = y[2] - y[0], v2z = z[2] - z[0];
        double v3x = x[3] - x[0], v3y = y[3] - y[0], v3z = z[3] - z[0];
        return det3(v1x, v1y, v1z, v2x, v2y, v2z, v3x, v3y, v3z);
    }

    double calculateVolume(const std::vector<Node3D>& nodes) const {
        return std::abs(signedVolume6(nodes)) / 6.0;
    }

    HeatFlux3D calculateHeatFlux(const std::vector<Node3D>& nodes) const {
        double b[4], c[4], d[4];
        computeGradientCoeffs(nodes, b, c, d);
        double sixV = std::abs(signedVolume6(nodes));

        double t[4] = {nodes[n1].temperature, nodes[n2].temperature,
                       nodes[n3].temperature, nodes[n4].temperature};

        double qx = -conductivity *
                    (b[0] * t[0] + b[1] * t[1] + b[2] * t[2] + b[3] * t[3]) /
                    sixV;
        double qy = -conductivity *
                    (c[0] * t[0] + c[1] * t[1] + c[2] * t[2] + c[3] * t[3]) /
                    sixV;
        double qz = -conductivity *
                    (d[0] * t[0] + d[1] * t[1] + d[2] * t[2] + d[3] * t[3]) /
                    sixV;
        return {qx, qy, qz};
    }

    void printInfo(const std::vector<Node3D>& nodes) const {
        HeatFlux3D q = calculateHeatFlux(nodes);
        std::cout << "Element (" << n1 << ", " << n2 << ", " << n3 << ", "
                  << n4 << "), heat flux = (" << q.qx << ", " << q.qy << ", "
                  << q.qz << ") W/m^2" << std::endl;
    }
};

#endif
