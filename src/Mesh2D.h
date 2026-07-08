#ifndef MESH2D_H
#define MESH2D_H

#include <stdexcept>
#include <string>
#include <vector>

#include "Element2D.h"
#include "Node2D.h"

struct Grid2D {
    std::vector<Node2D> nodes;
    std::vector<Element2D> elements;
    std::vector<int> leftNodes;
    std::vector<int> rightNodes;
    std::vector<int> topNodes;
    std::vector<int> bottomNodes;
};

class Mesh2D {
   public:
    // Generates a structured nx-by-ny grid of nodes over [0,width]x[0,height],
    // splitting every rectangular cell into two triangles along a fixed
    // bottom-left-to-top-right diagonal.
    static Grid2D generateRectangularGrid(double width, double height, int nx,
                                          int ny, double conductivity) {
        if (nx < 2 || ny < 2) {
            throw std::invalid_argument(
                "Mesh2D error: nx and ny must each be at least 2, got nx=" +
                std::to_string(nx) + ", ny=" + std::to_string(ny) + ".");
        }
        if (width <= 0.0 || height <= 0.0) {
            throw std::invalid_argument(
                "Mesh2D error: width and height must be positive, got "
                "width=" +
                std::to_string(width) + ", height=" + std::to_string(height) +
                ".");
        }
        if (conductivity <= 0.0) {
            throw std::invalid_argument(
                "Mesh2D error: conductivity must be positive, got " +
                std::to_string(conductivity) + ".");
        }

        Grid2D grid;

        auto index = [nx](int i, int j) { return j * nx + i; };

        grid.nodes.reserve(static_cast<size_t>(nx) * ny);
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                double x = (static_cast<double>(i) / (nx - 1)) * width;
                double y = (static_cast<double>(j) / (ny - 1)) * height;
                grid.nodes.push_back(Node2D(x, y, 0.0));
            }
        }

        grid.elements.reserve(static_cast<size_t>(2) * (nx - 1) * (ny - 1));
        for (int j = 0; j < ny - 1; ++j) {
            for (int i = 0; i < nx - 1; ++i) {
                int bl = index(i, j);
                int br = index(i + 1, j);
                int tr = index(i + 1, j + 1);
                int tl = index(i, j + 1);

                // Fixed bottom-left -> top-right diagonal (bl-tr) for every
                // cell, split into two CCW triangles.
                grid.elements.push_back(
                    Element2D(bl, br, tr, conductivity));
                grid.elements.push_back(
                    Element2D(bl, tr, tl, conductivity));
            }
        }

        for (int j = 0; j < ny; ++j) grid.leftNodes.push_back(index(0, j));
        for (int j = 0; j < ny; ++j) grid.rightNodes.push_back(index(nx - 1, j));
        for (int i = 0; i < nx; ++i) grid.bottomNodes.push_back(index(i, 0));
        for (int i = 0; i < nx; ++i) grid.topNodes.push_back(index(i, ny - 1));

        return grid;
    }
};

#endif
