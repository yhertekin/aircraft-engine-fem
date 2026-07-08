#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <set>
#include <vector>

#include "Element3D.h"
#include "Mesh3D.h"
#include "Node3D.h"
#include "Solver3D.h"

// TEST 1: node count/positions match the grid formula
TEST(Mesh3DTest, NodeCountAndPositions) {
    double width = 4.0, height = 2.0, depth = 3.0, k = 50.0;
    int nx = 4, ny = 3, nz = 3;
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    EXPECT_EQ(grid.nodes.size(), static_cast<size_t>(nx * ny * nz));

    for (int kk = 0; kk < nz; ++kk) {
        for (int j = 0; j < ny; ++j) {
            for (int i = 0; i < nx; ++i) {
                int idx = kk * (nx * ny) + j * nx + i;
                double expectedX = (static_cast<double>(i) / (nx - 1)) * width;
                double expectedY =
                    (static_cast<double>(j) / (ny - 1)) * height;
                double expectedZ =
                    (static_cast<double>(kk) / (nz - 1)) * depth;
                EXPECT_NEAR(grid.nodes[idx].x, expectedX, 1e-9);
                EXPECT_NEAR(grid.nodes[idx].y, expectedY, 1e-9);
                EXPECT_NEAR(grid.nodes[idx].z, expectedZ, 1e-9);
            }
        }
    }
}

// TEST 2: element count is exactly 6 tets per hex cell
TEST(Mesh3DTest, ElementCountIsSixPerCell) {
    int nx = 4, ny = 3, nz = 3;
    Grid3D grid = Mesh3D::generateBoxGrid(3.0, 2.0, 2.0, nx, ny, nz, 50.0);
    EXPECT_EQ(grid.elements.size(),
              static_cast<size_t>(6 * (nx - 1) * (ny - 1) * (nz - 1)));
}

// TEST 3: face node lists have correct sizes
TEST(Mesh3DTest, FaceNodeListsCorrect) {
    int nx = 4, ny = 3, nz = 5;
    Grid3D grid = Mesh3D::generateBoxGrid(3.0, 2.0, 4.0, nx, ny, nz, 50.0);

    EXPECT_EQ(grid.leftNodes.size(), static_cast<size_t>(ny * nz));
    EXPECT_EQ(grid.rightNodes.size(), static_cast<size_t>(ny * nz));
    EXPECT_EQ(grid.frontNodes.size(), static_cast<size_t>(nx * nz));
    EXPECT_EQ(grid.backNodes.size(), static_cast<size_t>(nx * nz));
    EXPECT_EQ(grid.bottomNodes.size(), static_cast<size_t>(nx * ny));
    EXPECT_EQ(grid.topNodes.size(), static_cast<size_t>(nx * ny));
}

namespace {

// Scans all elements for tets that share exactly 3 vertices with the given
// face's 4 corner node indices, and returns the set of unique triangles
// found (deduplicated, each as a sorted array). For a conforming mesh, this
// must be exactly {bl,br,tr} and {bl,tr,tl} regardless of whether the face
// is a domain boundary (one contributing cell) or internal (two
// independently-generated contributing cells that must agree).
std::set<std::array<int, 3>> collectFaceTriangles(const Grid3D& grid, int bl,
                                                   int br, int tr, int tl) {
    std::set<int> faceSet = {bl, br, tr, tl};
    std::set<std::array<int, 3>> tris;
    for (const auto& el : grid.elements) {
        int verts[4] = {el.n1, el.n2, el.n3, el.n4};
        std::vector<int> shared;
        for (int v : verts) {
            if (faceSet.count(v)) shared.push_back(v);
        }
        if (shared.size() == 3) {
            std::array<int, 3> tri = {shared[0], shared[1], shared[2]};
            std::sort(tri.begin(), tri.end());
            tris.insert(tri);
        }
    }
    return tris;
}

std::array<int, 3> sortedTri(int a, int b, int c) {
    std::array<int, 3> t = {a, b, c};
    std::sort(t.begin(), t.end());
    return t;
}

}  // namespace

// TEST 4: every hex cell's every face (boundary AND internal) splits along
// the analytically-predicted min-corner/max-corner diagonal -- the
// regression test for the 6-tet Kuhn decomposition's conformity. Internal
// faces are contributed independently by two adjacent cells; finding
// exactly 2 unique triangles (not 3 or 4) proves both cells agree.
TEST(Mesh3DTest, FaceConformityAcrossAdjacentCells) {
    double width = 2.0, height = 2.0, depth = 2.0, k = 50.0;
    int nx = 3, ny = 3, nz = 3;  // 2x2x2 cells -> genuine internal faces
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    auto index = [nx, ny](int i, int j, int kk) {
        return kk * (nx * ny) + j * nx + i;
    };

    int checked = 0;
    for (int kk = 0; kk < nz - 1; ++kk) {
        for (int j = 0; j < ny - 1; ++j) {
            for (int i = 0; i < nx - 1; ++i) {
                // z-normal faces (bottom/top of this cell): in-plane (x,y).
                for (int dz : {0, 1}) {
                    int bl = index(i, j, kk + dz);
                    int br = index(i + 1, j, kk + dz);
                    int tr = index(i + 1, j + 1, kk + dz);
                    int tl = index(i, j + 1, kk + dz);
                    auto tris = collectFaceTriangles(grid, bl, br, tr, tl);
                    EXPECT_EQ(tris.size(), 2u);
                    EXPECT_TRUE(tris.count(sortedTri(bl, br, tr)));
                    EXPECT_TRUE(tris.count(sortedTri(bl, tr, tl)));
                    checked++;
                }
                // x-normal faces (left/right of this cell): in-plane (y,z).
                for (int dx : {0, 1}) {
                    int bl = index(i + dx, j, kk);
                    int br = index(i + dx, j + 1, kk);
                    int tr = index(i + dx, j + 1, kk + 1);
                    int tl = index(i + dx, j, kk + 1);
                    auto tris = collectFaceTriangles(grid, bl, br, tr, tl);
                    EXPECT_EQ(tris.size(), 2u);
                    EXPECT_TRUE(tris.count(sortedTri(bl, br, tr)));
                    EXPECT_TRUE(tris.count(sortedTri(bl, tr, tl)));
                    checked++;
                }
                // y-normal faces (front/back of this cell): in-plane (x,z).
                for (int dy : {0, 1}) {
                    int bl = index(i, j + dy, kk);
                    int br = index(i + 1, j + dy, kk);
                    int tr = index(i + 1, j + dy, kk + 1);
                    int tl = index(i, j + dy, kk + 1);
                    auto tris = collectFaceTriangles(grid, bl, br, tr, tl);
                    EXPECT_EQ(tris.size(), 2u);
                    EXPECT_TRUE(tris.count(sortedTri(bl, br, tr)));
                    EXPECT_TRUE(tris.count(sortedTri(bl, tr, tl)));
                    checked++;
                }
            }
        }
    }
    EXPECT_GT(checked, 0);
}

// TEST 5: left/right Dirichlet + all 4 other faces insulated reduces to the
// exact 1D linear profile.
TEST(ThermalSolver3D, ReducesTo1DLinearProfile) {
    double width = 3.0, height = 1.0, depth = 1.0, k = 50.0;
    int nx = 4, ny = 3, nz = 3;
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    double hotEnd = 100.0, coldEnd = 25.0;
    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, hotEnd),
        FaceBoundaryCondition::dirichlet(Face::Right, coldEnd),
    };

    SolveInfo3D info = Solver3D::solveThermal3D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
        grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
        grid.bottomTris, grid.topTris, bcs);

    EXPECT_TRUE(info.converged);
    for (const auto& node : grid.nodes) {
        double expected = hotEnd + (coldEnd - hotEnd) * (node.x / width);
        EXPECT_NEAR(node.temperature, expected, 1e-5);
    }
}

// TEST 6: same check with distinct nx/ny/nz/width/height/depth/k, to catch
// an x/y/z axis-transposition bug.
TEST(ThermalSolver3D, ReducesTo1DLinearProfile_AlternateGridSize) {
    double width = 5.0, height = 2.0, depth = 3.0, k = 205.0;
    int nx = 6, ny = 4, nz = 3;
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    double hotEnd = 300.0, coldEnd = -10.0;
    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, hotEnd),
        FaceBoundaryCondition::dirichlet(Face::Right, coldEnd),
    };

    SolveInfo3D info = Solver3D::solveThermal3D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
        grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
        grid.bottomTris, grid.topTris, bcs);

    EXPECT_TRUE(info.converged);
    for (const auto& node : grid.nodes) {
        double expected = hotEnd + (coldEnd - hotEnd) * (node.x / width);
        EXPECT_NEAR(node.temperature, expected, 1e-4);
    }
}

// TEST 7: convective right face matches the closed-form series-resistance
// solution.
TEST(ThermalSolver3D, ConvectiveFaceMatchesSeriesResistanceClosedForm) {
    double width = 2.0, height = 1.0, depth = 1.0, k = 50.0;
    int nx = 5, ny = 3, nz = 3;
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    double hotEnd = 200.0, tAmbient = 25.0, h = 20.0;
    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, hotEnd),
        FaceBoundaryCondition::convective(Face::Right, tAmbient, h),
    };

    SolveInfo3D info = Solver3D::solveThermal3D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
        grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
        grid.bottomTris, grid.topTris, bcs);
    EXPECT_TRUE(info.converged);

    double q = (hotEnd - tAmbient) / (width / k + 1.0 / h);
    double expectedRightTemp = tAmbient + q / h;

    for (int idx : grid.rightNodes) {
        EXPECT_NEAR(grid.nodes[idx].temperature, expectedRightTemp, 1e-3);
    }
    for (const auto& node : grid.nodes) {
        double expected = hotEnd - q * node.x / k;
        EXPECT_NEAR(node.temperature, expected, 1e-3);
    }
}

// TEST 8: two faces from different priority tiers sharing a box edge --
// Left (tier 1) must win over Front (tier 2) along their shared edge.
TEST(ThermalSolver3D, EdgeDirichletPrecedenceIsDeterministic) {
    double width = 2.0, height = 2.0, depth = 2.0, k = 50.0;
    int nx = 4, ny = 4, nz = 4;
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, 100.0),
        FaceBoundaryCondition::dirichlet(Face::Front, 50.0),
    };

    SolveInfo3D info = Solver3D::solveThermal3D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
        grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
        grid.bottomTris, grid.topTris, bcs);
    EXPECT_TRUE(info.converged);

    // Shared edge: x=0 (left), y=0 (front), all z -- index(0,0,k).
    for (int kk = 0; kk < nz; ++kk) {
        int idx = kk * (nx * ny) + 0 * nx + 0;
        EXPECT_NEAR(grid.nodes[idx].temperature, 100.0, 1e-9);
    }
}

// TEST 9: three mutually-adjacent faces, one per priority tier, sharing a
// single corner -- Left must win.
TEST(ThermalSolver3D, CornerDirichletPrecedenceIsDeterministic) {
    double width = 2.0, height = 2.0, depth = 2.0, k = 50.0;
    int nx = 4, ny = 4, nz = 4;
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, 100.0),
        FaceBoundaryCondition::dirichlet(Face::Front, 50.0),
        FaceBoundaryCondition::dirichlet(Face::Bottom, 25.0),
    };

    SolveInfo3D info = Solver3D::solveThermal3D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
        grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
        grid.bottomTris, grid.topTris, bcs);
    EXPECT_TRUE(info.converged);

    int cornerIdx = 0;  // (0,0,0): shared by Left, Front, and Bottom.
    EXPECT_NEAR(grid.nodes[cornerIdx].temperature, 100.0, 1e-9);
}

// TEST 10: a corner/edge shared between a Dirichlet face and a Convective
// face must not be corrupted -- regression test for the isDirichlet guard
// on the convective-triangle stamping loop.
TEST(ThermalSolver3D, DirichletConvectiveCornerIsNotCorrupted) {
    double width = 2.0, height = 2.0, depth = 2.0, k = 50.0;
    int nx = 4, ny = 4, nz = 4;
    Grid3D grid =
        Mesh3D::generateBoxGrid(width, height, depth, nx, ny, nz, k);

    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, 100.0),
        FaceBoundaryCondition::convective(Face::Bottom, 25.0, 15.0),
    };

    SolveInfo3D info = Solver3D::solveThermal3D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
        grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
        grid.bottomTris, grid.topTris, bcs);
    EXPECT_TRUE(info.converged);

    // Shared edge: x=0 (left), z=0 (bottom), all y -- index(0,j,0).
    for (int j = 0; j < ny; ++j) {
        int idx = 0 * (nx * ny) + j * nx + 0;
        EXPECT_NEAR(grid.nodes[idx].temperature, 100.0, 1e-9);
    }
}

// TEST 11: Tet4 stiffness matches an independently hand-computed unit right
// tetrahedron -- validates the cofactor formulas directly.
TEST(ElementTest3D, StiffnessMatchesHandComputedRightTet) {
    std::vector<Node3D> nodes = {
        Node3D(0.0, 0.0, 0.0, 0.0),
        Node3D(1.0, 0.0, 0.0, 0.0),
        Node3D(0.0, 1.0, 0.0, 0.0),
        Node3D(0.0, 0.0, 1.0, 0.0),
    };
    double k = 1.0;
    Element3D element(0, 1, 2, 3, k);

    double b[4], c[4], d[4];
    element.computeGradientCoeffs(nodes, b, c, d);
    double volume = element.calculateVolume(nodes);
    EXPECT_NEAR(volume, 1.0 / 6.0, 1e-9);

    double factor = k / (36.0 * volume);
    double Ke[4][4];
    for (int p = 0; p < 4; ++p) {
        for (int q = 0; q < 4; ++q) {
            Ke[p][q] = factor * (b[p] * b[q] + c[p] * c[q] + d[p] * d[q]);
        }
    }

    double expected[4][4] = {
        {0.5, -1.0 / 6.0, -1.0 / 6.0, -1.0 / 6.0},
        {-1.0 / 6.0, 1.0 / 6.0, 0.0, 0.0},
        {-1.0 / 6.0, 0.0, 1.0 / 6.0, 0.0},
        {-1.0 / 6.0, 0.0, 0.0, 1.0 / 6.0},
    };
    for (int p = 0; p < 4; ++p) {
        for (int q = 0; q < 4; ++q) {
            EXPECT_NEAR(Ke[p][q], expected[p][q], 1e-9);
        }
    }
}

// TEST 12: heat flux from a manufactured linear temperature field matches
// the exact analytical gradient.
TEST(ElementTest3D, HeatFluxFromManufacturedLinearField) {
    std::vector<Node3D> nodes = {
        Node3D(0.0, 0.0, 0.0, 0.0),
        Node3D(2.0, 0.0, 0.0, 0.0),
        Node3D(0.0, 3.0, 0.0, 0.0),
        Node3D(0.0, 0.0, 4.0, 0.0),
    };
    double k = 10.0;
    Element3D element(0, 1, 2, 3, k);

    double a = 5.0, bb = 2.0, cc = -1.0, dd = 3.0;  // T = a+bx+cy+dz
    for (auto& n : nodes) n.temperature = a + bb * n.x + cc * n.y + dd * n.z;

    HeatFlux3D q = element.calculateHeatFlux(nodes);
    EXPECT_NEAR(q.qx, -k * bb, 1e-9);
    EXPECT_NEAR(q.qy, -k * cc, 1e-9);
    EXPECT_NEAR(q.qz, -k * dd, 1e-9);
}

// TEST 13: degenerate grid dimensions throw
TEST(ErrorHandling3D, DegenerateGridThrows) {
    EXPECT_THROW(Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 1, 4, 4, 50.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 4, 1, 4, 50.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 4, 4, 1, 50.0),
                 std::invalid_argument);
}

// TEST 14: non-positive width/height/depth throw
TEST(ErrorHandling3D, NonPositiveDimensionsThrows) {
    EXPECT_THROW(Mesh3D::generateBoxGrid(0.0, 1.0, 1.0, 4, 4, 4, 50.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh3D::generateBoxGrid(3.0, -1.0, 1.0, 4, 4, 4, 50.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh3D::generateBoxGrid(3.0, 1.0, 0.0, 4, 4, 4, 50.0),
                 std::invalid_argument);
}

// TEST 15: non-positive conductivity throws eagerly at mesh generation
TEST(ErrorHandling3D, NonPositiveConductivityThrows) {
    EXPECT_THROW(Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 4, 4, 4, 0.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 4, 4, 4, -5.0),
                 std::invalid_argument);
}

// TEST 16: duplicate boundary condition on the same face throws
TEST(ErrorHandling3D, DuplicateFaceBcThrows) {
    Grid3D grid = Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 4, 4, 4, 50.0);
    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, 100.0),
        FaceBoundaryCondition::dirichlet(Face::Left, 50.0),
    };
    EXPECT_THROW(
        Solver3D::solveThermal3D(
            grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
            grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
            grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
            grid.bottomTris, grid.topTris, bcs),
        std::invalid_argument);
}

// TEST 17: no boundary conditions at all throws
TEST(ErrorHandling3D, NoBoundaryConditionsThrows) {
    Grid3D grid = Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 4, 4, 4, 50.0);
    std::vector<FaceBoundaryCondition> bcs;
    EXPECT_THROW(
        Solver3D::solveThermal3D(
            grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
            grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
            grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
            grid.bottomTris, grid.topTris, bcs),
        std::invalid_argument);
}

// TEST 18: convective BC with non-positive h throws
TEST(ErrorHandling3D, ConvectiveNonPositiveHThrows) {
    Grid3D grid = Mesh3D::generateBoxGrid(3.0, 1.0, 1.0, 4, 4, 4, 50.0);
    std::vector<FaceBoundaryCondition> bcs = {
        FaceBoundaryCondition::dirichlet(Face::Left, 100.0),
        FaceBoundaryCondition::convective(Face::Right, 25.0, 0.0),
    };
    EXPECT_THROW(
        Solver3D::solveThermal3D(
            grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
            grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
            grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
            grid.bottomTris, grid.topTris, bcs),
        std::invalid_argument);
}
