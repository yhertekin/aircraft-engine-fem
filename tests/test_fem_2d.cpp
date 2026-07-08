#include <gtest/gtest.h>

#include <vector>

#include "Element2D.h"
#include "Mesh2D.h"
#include "Node2D.h"
#include "Solver2D.h"

// TEST 1: node count/positions match the grid formula
TEST(Mesh2DTest, NodeCountAndPositions) {
    double width = 4.0, height = 2.0, k = 50.0;
    int nx = 5, ny = 3;
    Grid2D grid = Mesh2D::generateRectangularGrid(width, height, nx, ny, k);

    EXPECT_EQ(grid.nodes.size(), static_cast<size_t>(nx * ny));
    EXPECT_EQ(grid.elements.size(),
              static_cast<size_t>(2 * (nx - 1) * (ny - 1)));

    for (int j = 0; j < ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            int idx = j * nx + i;
            double expectedX = (static_cast<double>(i) / (nx - 1)) * width;
            double expectedY = (static_cast<double>(j) / (ny - 1)) * height;
            EXPECT_NEAR(grid.nodes[idx].x, expectedX, 1e-9);
            EXPECT_NEAR(grid.nodes[idx].y, expectedY, 1e-9);
        }
    }
}

// TEST 2: boundary node lists have correct lengths and shared corners
TEST(Mesh2DTest, BoundaryNodeListsCorrect) {
    int nx = 4, ny = 3;
    Grid2D grid = Mesh2D::generateRectangularGrid(3.0, 2.0, nx, ny, 50.0);

    EXPECT_EQ(grid.leftNodes.size(), static_cast<size_t>(ny));
    EXPECT_EQ(grid.rightNodes.size(), static_cast<size_t>(ny));
    EXPECT_EQ(grid.topNodes.size(), static_cast<size_t>(nx));
    EXPECT_EQ(grid.bottomNodes.size(), static_cast<size_t>(nx));

    EXPECT_EQ(grid.leftNodes.front(), grid.bottomNodes.front());  // (0,0)
    EXPECT_EQ(grid.leftNodes.back(), grid.topNodes.front());      // (0,ny-1)
    EXPECT_EQ(grid.rightNodes.front(), grid.bottomNodes.back());  // (nx-1,0)
    EXPECT_EQ(grid.rightNodes.back(), grid.topNodes.back());      // (nx-1,ny-1)
}

// TEST 3: left/right Dirichlet + insulated top/bottom reduces to the exact
// 1D linear profile.
TEST(ThermalSolver2D, ReducesTo1DLinearProfile) {
    double width = 3.0, height = 1.0, k = 50.0;
    int nx = 4, ny = 3;
    Grid2D grid = Mesh2D::generateRectangularGrid(width, height, nx, ny, k);

    double hotEnd = 100.0, coldEnd = 25.0;
    std::vector<EdgeBoundaryCondition> bcs = {
        EdgeBoundaryCondition::dirichlet(Side::Left, hotEnd),
        EdgeBoundaryCondition::dirichlet(Side::Right, coldEnd),
    };

    SolveInfo2D info = Solver2D::solveThermal2D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.topNodes, grid.bottomNodes, bcs);

    EXPECT_TRUE(info.converged);
    for (const auto& node : grid.nodes) {
        double expected = hotEnd + (coldEnd - hotEnd) * (node.x / width);
        EXPECT_NEAR(node.temperature, expected, 1e-6);
    }
}

// TEST 4: same check with different nx/ny/width/height/k, to catch an x/y
// (i/j) transposition bug.
TEST(ThermalSolver2D, ReducesTo1DLinearProfile_AlternateGridSize) {
    double width = 5.0, height = 2.0, k = 205.0;
    int nx = 6, ny = 4;
    Grid2D grid = Mesh2D::generateRectangularGrid(width, height, nx, ny, k);

    double hotEnd = 300.0, coldEnd = -10.0;
    std::vector<EdgeBoundaryCondition> bcs = {
        EdgeBoundaryCondition::dirichlet(Side::Left, hotEnd),
        EdgeBoundaryCondition::dirichlet(Side::Right, coldEnd),
    };

    SolveInfo2D info = Solver2D::solveThermal2D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.topNodes, grid.bottomNodes, bcs);

    EXPECT_TRUE(info.converged);
    for (const auto& node : grid.nodes) {
        double expected = hotEnd + (coldEnd - hotEnd) * (node.x / width);
        EXPECT_NEAR(node.temperature, expected, 1e-5);
    }
}

// TEST 5: convective right edge matches the closed-form series-resistance
// solution (same family as the 1D convective test).
TEST(ThermalSolver2D, ConvectiveEdgeMatchesSeriesResistanceClosedForm) {
    double width = 2.0, height = 1.0, k = 50.0;
    int nx = 5, ny = 4;
    Grid2D grid = Mesh2D::generateRectangularGrid(width, height, nx, ny, k);

    double hotEnd = 200.0, tAmbient = 25.0, h = 20.0;
    std::vector<EdgeBoundaryCondition> bcs = {
        EdgeBoundaryCondition::dirichlet(Side::Left, hotEnd),
        EdgeBoundaryCondition::convective(Side::Right, tAmbient, h),
    };

    SolveInfo2D info = Solver2D::solveThermal2D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.topNodes, grid.bottomNodes, bcs);
    EXPECT_TRUE(info.converged);

    double q = (hotEnd - tAmbient) / (width / k + 1.0 / h);
    double expectedRightTemp = tAmbient + q / h;

    for (int idx : grid.rightNodes) {
        EXPECT_NEAR(grid.nodes[idx].temperature, expectedRightTemp, 1e-4);
    }
    for (const auto& node : grid.nodes) {
        double expected = hotEnd - q * node.x / k;
        EXPECT_NEAR(node.temperature, expected, 1e-4);
    }
}

// TEST 6: differing Dirichlet values sharing a corner resolve deterministically
// -- vertical edges (Left/Right) win over horizontal edges (Top/Bottom).
TEST(ThermalSolver2D, CornerDirichletPrecedenceIsDeterministic) {
    double width = 2.0, height = 2.0, k = 50.0;
    int nx = 4, ny = 4;
    Grid2D grid = Mesh2D::generateRectangularGrid(width, height, nx, ny, k);

    std::vector<EdgeBoundaryCondition> bcs = {
        EdgeBoundaryCondition::dirichlet(Side::Left, 100.0),
        EdgeBoundaryCondition::dirichlet(Side::Bottom, 50.0),
    };

    SolveInfo2D info = Solver2D::solveThermal2D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.topNodes, grid.bottomNodes, bcs);
    EXPECT_TRUE(info.converged);

    int cornerIdx = grid.leftNodes.front();  // (0,0), shared with bottomNodes
    EXPECT_NEAR(grid.nodes[cornerIdx].temperature, 100.0, 1e-9);
}

// TEST 7: a corner shared between a Dirichlet edge and a Convective edge
// must not be corrupted by the convective stamp -- regression test for the
// isDirichlet guard on the convective-segment loop.
TEST(ThermalSolver2D, CornerDirichletConvectiveCornerIsNotCorrupted) {
    double width = 2.0, height = 2.0, k = 50.0;
    int nx = 4, ny = 4;
    Grid2D grid = Mesh2D::generateRectangularGrid(width, height, nx, ny, k);

    std::vector<EdgeBoundaryCondition> bcs = {
        EdgeBoundaryCondition::dirichlet(Side::Left, 100.0),
        EdgeBoundaryCondition::convective(Side::Bottom, 25.0, 15.0),
    };

    SolveInfo2D info = Solver2D::solveThermal2D(
        grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
        grid.topNodes, grid.bottomNodes, bcs);
    EXPECT_TRUE(info.converged);

    int cornerIdx = grid.leftNodes.front();  // (0,0), shared with bottomNodes
    EXPECT_NEAR(grid.nodes[cornerIdx].temperature, 100.0, 1e-9);
}

// TEST 8: heat flux computed from a manufactured linear temperature field
// matches the exact analytical gradient.
TEST(ElementTest2D, HeatFluxFromManufacturedLinearField) {
    std::vector<Node2D> nodes = {
        Node2D(0.0, 0.0, 0.0),
        Node2D(2.0, 0.0, 0.0),
        Node2D(0.0, 3.0, 0.0),
    };
    double k = 10.0;
    Element2D element(0, 1, 2, k);

    double a = 5.0, b = 2.0, c = -3.0;  // T(x,y) = a + b*x + c*y
    for (auto& n : nodes) n.temperature = a + b * n.x + c * n.y;

    HeatFlux2D q = element.calculateHeatFlux(nodes);
    EXPECT_NEAR(q.qx, -k * b, 1e-9);
    EXPECT_NEAR(q.qy, -k * c, 1e-9);
}

// TEST 9: degenerate grid dimensions throw
TEST(ErrorHandling2D, DegenerateGridThrows) {
    EXPECT_THROW(Mesh2D::generateRectangularGrid(3.0, 1.0, 1, 4, 50.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh2D::generateRectangularGrid(3.0, 1.0, 4, 1, 50.0),
                 std::invalid_argument);
}

// TEST 10: non-positive width/height throw
TEST(ErrorHandling2D, NonPositiveDimensionsThrows) {
    EXPECT_THROW(Mesh2D::generateRectangularGrid(0.0, 1.0, 4, 4, 50.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh2D::generateRectangularGrid(3.0, -1.0, 4, 4, 50.0),
                 std::invalid_argument);
}

// TEST 11: non-positive conductivity throws eagerly at mesh generation
TEST(ErrorHandling2D, NonPositiveConductivityThrows) {
    EXPECT_THROW(Mesh2D::generateRectangularGrid(3.0, 1.0, 4, 4, 0.0),
                 std::invalid_argument);
    EXPECT_THROW(Mesh2D::generateRectangularGrid(3.0, 1.0, 4, 4, -5.0),
                 std::invalid_argument);
}

// TEST 12: duplicate boundary condition on the same side throws
TEST(ErrorHandling2D, DuplicateSideBcThrows) {
    Grid2D grid = Mesh2D::generateRectangularGrid(3.0, 1.0, 4, 4, 50.0);
    std::vector<EdgeBoundaryCondition> bcs = {
        EdgeBoundaryCondition::dirichlet(Side::Left, 100.0),
        EdgeBoundaryCondition::dirichlet(Side::Left, 50.0),
    };
    EXPECT_THROW(Solver2D::solveThermal2D(grid.nodes, grid.elements,
                                          grid.leftNodes, grid.rightNodes,
                                          grid.topNodes, grid.bottomNodes,
                                          bcs),
                 std::invalid_argument);
}

// TEST 13: no boundary conditions at all throws
TEST(ErrorHandling2D, NoBoundaryConditionsThrows) {
    Grid2D grid = Mesh2D::generateRectangularGrid(3.0, 1.0, 4, 4, 50.0);
    std::vector<EdgeBoundaryCondition> bcs;
    EXPECT_THROW(Solver2D::solveThermal2D(grid.nodes, grid.elements,
                                          grid.leftNodes, grid.rightNodes,
                                          grid.topNodes, grid.bottomNodes,
                                          bcs),
                 std::invalid_argument);
}

// TEST 14: convective BC with non-positive h throws
TEST(ErrorHandling2D, ConvectiveNonPositiveHThrows) {
    Grid2D grid = Mesh2D::generateRectangularGrid(3.0, 1.0, 4, 4, 50.0);
    std::vector<EdgeBoundaryCondition> bcs = {
        EdgeBoundaryCondition::dirichlet(Side::Left, 100.0),
        EdgeBoundaryCondition::convective(Side::Right, 25.0, 0.0),
    };
    EXPECT_THROW(Solver2D::solveThermal2D(grid.nodes, grid.elements,
                                          grid.leftNodes, grid.rightNodes,
                                          grid.topNodes, grid.bottomNodes,
                                          bcs),
                 std::invalid_argument);
}
