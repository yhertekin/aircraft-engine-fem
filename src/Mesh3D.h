#ifndef MESH3D_H
#define MESH3D_H

#include <array>
#include <stdexcept>
#include <string>
#include <vector>

#include "Element3D.h"
#include "Node3D.h"

struct Grid3D {
    std::vector<Node3D> nodes;
    std::vector<Element3D> elements;
    std::vector<int> leftNodes;
    std::vector<int> rightNodes;
    std::vector<int> frontNodes;
    std::vector<int> backNodes;
    std::vector<int> bottomNodes;
    std::vector<int> topNodes;
    std::vector<std::array<int, 3>> leftTris;
    std::vector<std::array<int, 3>> rightTris;
    std::vector<std::array<int, 3>> frontTris;
    std::vector<std::array<int, 3>> backTris;
    std::vector<std::array<int, 3>> bottomTris;
    std::vector<std::array<int, 3>> topTris;
};

class Mesh3D {
   public:
    // Generates a structured nx-by-ny-by-nz grid of nodes over
    // [0,width]x[0,height]x[0,depth], splitting every hexahedral cell into
    // 6 tetrahedra via a fixed Kuhn/Freudenthal decomposition sharing the
    // cell's (0,0,0)-to-(1,1,1) main diagonal. This decomposition is
    // conforming (every shared face between adjacent cells is split along
    // the same diagonal from both cells' perspective, since the diagonal is
    // determined purely by that face's own min-corner/max-corner grid
    // coordinates) -- see Mesh3DTest.FaceConformityAcrossAdjacentCells.
    static Grid3D generateBoxGrid(double width, double height, double depth,
                                  int nx, int ny, int nz,
                                  double conductivity) {
        if (nx < 2 || ny < 2 || nz < 2) {
            throw std::invalid_argument(
                "Mesh3D error: nx, ny, and nz must each be at least 2, got "
                "nx=" +
                std::to_string(nx) + ", ny=" + std::to_string(ny) +
                ", nz=" + std::to_string(nz) + ".");
        }
        if (width <= 0.0 || height <= 0.0 || depth <= 0.0) {
            throw std::invalid_argument(
                "Mesh3D error: width, height, and depth must be positive, "
                "got width=" +
                std::to_string(width) + ", height=" + std::to_string(height) +
                ", depth=" + std::to_string(depth) + ".");
        }
        if (conductivity <= 0.0) {
            throw std::invalid_argument(
                "Mesh3D error: conductivity must be positive, got " +
                std::to_string(conductivity) + ".");
        }

        Grid3D grid;

        auto index = [nx, ny](int i, int j, int k) {
            return k * (nx * ny) + j * nx + i;
        };

        grid.nodes.reserve(static_cast<size_t>(nx) * ny * nz);
        for (int k = 0; k < nz; ++k) {
            for (int j = 0; j < ny; ++j) {
                for (int i = 0; i < nx; ++i) {
                    double x = (static_cast<double>(i) / (nx - 1)) * width;
                    double y = (static_cast<double>(j) / (ny - 1)) * height;
                    double z = (static_cast<double>(k) / (nz - 1)) * depth;
                    grid.nodes.push_back(Node3D(x, y, z, 0.0));
                }
            }
        }

        grid.elements.reserve(static_cast<size_t>(6) * (nx - 1) * (ny - 1) *
                              (nz - 1));
        for (int k = 0; k < nz - 1; ++k) {
            for (int j = 0; j < ny - 1; ++j) {
                for (int i = 0; i < nx - 1; ++i) {
                    int c0 = index(i, j, k);
                    int c1 = index(i + 1, j, k);
                    int c2 = index(i + 1, j + 1, k);
                    int c3 = index(i, j + 1, k);
                    int c4 = index(i, j, k + 1);
                    int c5 = index(i + 1, j, k + 1);
                    int c6 = index(i + 1, j + 1, k + 1);
                    int c7 = index(i, j + 1, k + 1);

                    // Fixed 6-tet Kuhn decomposition sharing diagonal c0-c6,
                    // identical in every cell.
                    grid.elements.push_back(
                        Element3D(c0, c4, c7, c6, conductivity));
                    grid.elements.push_back(
                        Element3D(c0, c3, c7, c6, conductivity));
                    grid.elements.push_back(
                        Element3D(c0, c4, c5, c6, conductivity));
                    grid.elements.push_back(
                        Element3D(c0, c1, c5, c6, conductivity));
                    grid.elements.push_back(
                        Element3D(c0, c3, c2, c6, conductivity));
                    grid.elements.push_back(
                        Element3D(c0, c1, c2, c6, conductivity));
                }
            }
        }

        // Every face's quad splits as {bl,br,tr} + {bl,tr,tl} -- the same
        // fixed diagonal (bl-tr) rule Mesh2D itself already uses, applied
        // per boundary face using that face's own two in-plane axes.
        auto addQuad = [](std::vector<std::array<int, 3>>& tris, int bl,
                          int br, int tr, int tl) {
            tris.push_back({bl, br, tr});
            tris.push_back({bl, tr, tl});
        };

        for (int k = 0; k < nz; ++k) {
            for (int j = 0; j < ny; ++j) {
                grid.leftNodes.push_back(index(0, j, k));
                grid.rightNodes.push_back(index(nx - 1, j, k));
            }
        }
        for (int k = 0; k < nz; ++k) {
            for (int i = 0; i < nx; ++i) {
                grid.frontNodes.push_back(index(i, 0, k));
                grid.backNodes.push_back(index(i, ny - 1, k));
            }
        }
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                grid.bottomNodes.push_back(index(i, j, 0));
                grid.topNodes.push_back(index(i, j, nz - 1));
            }
        }

        // Left/right faces: in-plane axes (y,z).
        for (int k = 0; k < nz - 1; ++k) {
            for (int j = 0; j < ny - 1; ++j) {
                addQuad(grid.leftTris, index(0, j, k), index(0, j + 1, k),
                       index(0, j + 1, k + 1), index(0, j, k + 1));
                addQuad(grid.rightTris, index(nx - 1, j, k),
                       index(nx - 1, j + 1, k), index(nx - 1, j + 1, k + 1),
                       index(nx - 1, j, k + 1));
            }
        }
        // Front/back faces: in-plane axes (x,z).
        for (int k = 0; k < nz - 1; ++k) {
            for (int i = 0; i < nx - 1; ++i) {
                addQuad(grid.frontTris, index(i, 0, k), index(i + 1, 0, k),
                       index(i + 1, 0, k + 1), index(i, 0, k + 1));
                addQuad(grid.backTris, index(i, ny - 1, k),
                       index(i + 1, ny - 1, k), index(i + 1, ny - 1, k + 1),
                       index(i, ny - 1, k + 1));
            }
        }
        // Bottom/top faces: in-plane axes (x,y).
        for (int j = 0; j < ny - 1; ++j) {
            for (int i = 0; i < nx - 1; ++i) {
                addQuad(grid.bottomTris, index(i, j, 0), index(i + 1, j, 0),
                       index(i + 1, j + 1, 0), index(i, j + 1, 0));
                addQuad(grid.topTris, index(i, j, nz - 1),
                       index(i + 1, j, nz - 1), index(i + 1, j + 1, nz - 1),
                       index(i, j + 1, nz - 1));
            }
        }

        return grid;
    }
};

#endif
