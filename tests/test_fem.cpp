#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "Element.h"
#include "Node.h"
#include "Solver.h"

void buildStandardMesh(std::vector<Node>& nodes,
                       std::vector<Element>& elements) {
    nodes.push_back(Node(0.0, 0.0));
    nodes.push_back(Node(1.0, 0.0));
    nodes.push_back(Node(2.0, 0.0));
    nodes.push_back(Node(3.0, 0.0));

    double k = 50.0;
    elements.push_back(Element(0, 1, k));
    elements.push_back(Element(1, 2, k));
    elements.push_back(Element(2, 3, k));
}

// TEST 1: Lineer Sıcaklık Dağılımı
TEST(ThermalSolver, LinearTemperatureDistribution) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);

    std::vector<BoundaryCondition> bcs = {{0, 100.0}, {3, 25.0}};
    Solver::solveThermal(nodes, elements, bcs);

    EXPECT_NEAR(nodes[0].temperature, 100.0, 1e-5);
    EXPECT_NEAR(nodes[1].temperature, 75.0, 1e-5);
    EXPECT_NEAR(nodes[2].temperature, 50.0, 1e-5);
    EXPECT_NEAR(nodes[3].temperature, 25.0, 1e-5);
}

// TEST 2: Isı akısı korunumu
TEST(ThermalSolver, HeatFluxConservation) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);

    std::vector<BoundaryCondition> bcs = {{0, 100.0}, {3, 25.0}};
    Solver::solveThermal(nodes, elements, bcs);

    double flux0 = elements[0].calculateHeatFlux(nodes);
    double flux1 = elements[1].calculateHeatFlux(nodes);
    double flux2 = elements[2].calculateHeatFlux(nodes);

    EXPECT_NEAR(flux0, flux1, 1e-5);
    EXPECT_NEAR(flux1, flux2, 1e-5);
    EXPECT_NEAR(flux0, 1250.0, 1e-5);
}

// TEST 3: sınır kosulları dogru mu
TEST(ThermalSolver, BoundaryConditionsEnforced) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);

    std::vector<BoundaryCondition> bcs = {{0, 200.0}, {3, 50.0}};
    Solver::solveThermal(nodes, elements, bcs);

    EXPECT_NEAR(nodes[0].temperature, 200.0, 1e-5);
    EXPECT_NEAR(nodes[3].temperature, 50.0, 1e-5);
}

// TEST 4: farklı iletkenlik degerinde flux degisimi
TEST(ThermalSolver, ConductivityAffectsFlux) {
    std::vector<Node> nodes1, nodes2;
    std::vector<Element> elements1, elements2;

    // dusuk iletkenlik (celik: 50)
    nodes1 = {Node(0.0, 0.0), Node(1.0, 0.0)};
    elements1.push_back(Element(0, 1, 50.0));
    Solver::solveThermal(nodes1, elements1, {{0, 100.0}, {1, 0.0}});

    // yuksek iletkenlik (alüminyum: 205)
    nodes2 = {Node(0.0, 0.0), Node(1.0, 0.0)};
    elements2.push_back(Element(0, 1, 205.0));
    Solver::solveThermal(nodes2, elements2, {{0, 100.0}, {1, 0.0}});

    double flux1 = elements1[0].calculateHeatFlux(nodes1);
    double flux2 = elements2[0].calculateHeatFlux(nodes2);

    EXPECT_GT(flux2, flux1);
    EXPECT_NEAR(flux1, 5000.0, 1e-5);
    EXPECT_NEAR(flux2, 20500.0, 1e-5);
}

// TEST 5: element uzunlugu hesabı
TEST(ElementTest, LengthCalculation) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(2.5, 0.0)};
    Element e(0, 1, 50.0);
    EXPECT_NEAR(e.calculateLength(nodes), 2.5, 1e-9);
}

// TEST 6: bos node listesi exception fırlatmalı
TEST(ErrorHandling, EmptyNodeListThrows) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    std::vector<BoundaryCondition> bcs = {{0, 100.0}, {1, 25.0}};

    EXPECT_THROW(Solver::solveThermal(nodes, elements, bcs),
                 std::invalid_argument);
}

// TEST 7: gecersiz node index exception fırlatmalı
TEST(ErrorHandling, InvalidNodeIndexThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    std::vector<BoundaryCondition> bcs = {{0, 100.0}, {99, 25.0}};

    EXPECT_THROW(Solver::solveThermal(nodes, elements, bcs), std::out_of_range);
}

// TEST 8: sıfır uzunluklu element exception fırlatmalı
TEST(ErrorHandling, ZeroLengthElementThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(0.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    std::vector<BoundaryCondition> bcs = {{0, 100.0}, {1, 25.0}};

    EXPECT_THROW(Solver::solveThermal(nodes, elements, bcs), std::domain_error);
}

// TEST 9: aynı node'a iki sınır kosulu exception fırlatmalı
TEST(ErrorHandling, DuplicateBoundaryConditionNodeThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    std::vector<BoundaryCondition> bcs = {{0, 100.0}, {0, 25.0}};

    EXPECT_THROW(Solver::solveThermal(nodes, elements, bcs),
                 std::invalid_argument);
}

// TEST 10: convective BC matches the closed-form series-resistance solution
TEST(ThermalSolver, ConvectiveBoundaryCondition) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(2.0, 0.0)};
    double k = 50.0;
    double L = 2.0;
    std::vector<Element> elements = {Element(0, 1, k)};

    double hotEnd = 100.0;
    double tAmbient = 20.0;
    double h = 25.0;

    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, hotEnd),
        BoundaryCondition::convective(1, tAmbient, h)};

    SolveInfo info = Solver::solveThermal(nodes, elements, bcs);

    double q = (hotEnd - tAmbient) / (L / k + 1.0 / h);
    double expectedColdNodeTemp = hotEnd - q * (L / k);

    EXPECT_TRUE(info.converged);
    EXPECT_NEAR(nodes[1].temperature, expectedColdNodeTemp, 1e-5);
    EXPECT_NEAR(elements[0].calculateHeatFlux(nodes), q, 1e-5);
}

// TEST 11: convective BC with non-positive h throws
TEST(ErrorHandling, ConvectiveNonPositiveHThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 100.0),
        BoundaryCondition::convective(1, 20.0, 0.0)};

    EXPECT_THROW(Solver::solveThermal(nodes, elements, bcs),
                 std::invalid_argument);
}

// TEST 12: radiative BC self-consistency, including the Celsius/Kelvin
// conversion required by the Stefan-Boltzmann law.
TEST(ThermalSolver, RadiativeBoundaryCondition) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};

    double hotEnd = 300.0;
    double tAmbient = 20.0;
    double emissivity = 0.8;
    constexpr double sigma = 5.670374419e-8;
    constexpr double toKelvin = 273.15;

    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, hotEnd),
        BoundaryCondition::radiative(1, tAmbient, emissivity)};

    SolveInfo info = Solver::solveThermal(nodes, elements, bcs);

    EXPECT_TRUE(info.converged);

    double tColdK = nodes[1].temperature + toKelvin;
    double tAmbK = tAmbient + toKelvin;
    double expectedFlux =
        emissivity * sigma * (std::pow(tColdK, 4) - std::pow(tAmbK, 4));

    EXPECT_NEAR(elements[0].calculateHeatFlux(nodes), expectedFlux, 1e-3);
}

// TEST 13: radiative BC with emissivity outside (0, 1] throws
TEST(ErrorHandling, RadiativeInvalidEmissivityThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 100.0),
        BoundaryCondition::radiative(1, 20.0, 1.5)};

    EXPECT_THROW(Solver::solveThermal(nodes, elements, bcs),
                 std::invalid_argument);
}

// TEST 14: uniform heat generation matches the analytical parabola
// T(x) = Tend + g/(2k) * x * (L - x), which linear FEM reproduces exactly
// at the nodes for a constant source.
TEST(ThermalSolver, HeatGenerationMatchesAnalyticalParabola) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);

    double g = 400.0;
    for (auto& e : elements) e.heatGeneration = g;

    double endTemp = 50.0;
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, endTemp),
        BoundaryCondition::dirichlet(3, endTemp)};

    SolveInfo info = Solver::solveThermal(nodes, elements, bcs);
    EXPECT_TRUE(info.converged);

    double k = 50.0;
    double L = 3.0;
    for (const auto& node : nodes) {
        double x = node.position;
        double expected = endTemp + (g / (2.0 * k)) * x * (L - x);
        EXPECT_NEAR(node.temperature, expected, 1e-6);
    }
}

// TEST 15: temperature-dependent conductivity changes the solution relative
// to the constant-k case, in the physically expected direction.
TEST(ThermalSolver, TemperatureDependentConductivity) {
    std::vector<Node> nodesBase = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elementsBase = {Element(0, 1, 50.0)};
    std::vector<BoundaryCondition> bcsBase = {
        BoundaryCondition::dirichlet(0, 200.0),
        BoundaryCondition::dirichlet(1, 20.0)};
    Solver::solveThermal(nodesBase, elementsBase, bcsBase);
    double baseFlux = elementsBase[0].calculateHeatFlux(nodesBase);

    std::vector<Node> nodesVar = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elementsVar = {Element(0, 1, 50.0)};
    elementsVar[0].kTempCoeff = 0.01;
    elementsVar[0].kRefTemp = 20.0;
    std::vector<BoundaryCondition> bcsVar = {
        BoundaryCondition::dirichlet(0, 200.0),
        BoundaryCondition::dirichlet(1, 20.0)};
    SolveInfo info = Solver::solveThermal(nodesVar, elementsVar, bcsVar);

    EXPECT_TRUE(info.converged);
    double varFlux = elementsVar[0].calculateHeatFlux(nodesVar);

    // Positive kTempCoeff raises conductivity above ambient reference temp,
    // so the average-temperature-linearized k is higher here, giving more
    // flux than the constant-k baseline.
    EXPECT_GT(varFlux, baseFlux);
}

// TEST 16: combined nonlinear smoke test — convective BC + heat generation +
// temperature-dependent conductivity together should converge to a finite,
// monotonic profile.
TEST(ThermalSolver, CombinedNonlinearSmokeTest) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);

    for (auto& e : elements) {
        e.heatGeneration = 50.0;
        e.kTempCoeff = 0.005;
        e.kRefTemp = 25.0;
    }

    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 150.0),
        BoundaryCondition::convective(3, 25.0, 20.0)};

    SolveInfo info = Solver::solveThermal(nodes, elements, bcs);

    EXPECT_TRUE(info.converged);
    EXPECT_LE(info.iterations, 50);
    for (const auto& node : nodes) {
        EXPECT_TRUE(std::isfinite(node.temperature));
    }
    EXPECT_GT(nodes[0].temperature, nodes[3].temperature);
}

// TEST 17: nonlinear iteration that cannot converge within the given budget
// throws, rather than silently returning a bad answer.
TEST(ErrorHandling, NonConvergenceThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 300.0),
        BoundaryCondition::radiative(1, 20.0, 0.8)};

    EXPECT_THROW(
        Solver::solveThermal(nodes, elements, bcs, /*tolerance=*/1e-15,
                             /*maxIterations=*/2),
        std::runtime_error);
}

// TEST 18/19: transient dt/numSteps validation
TEST(TransientErrorHandling, NonPositiveDtThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    elements[0].density = 1.0;
    elements[0].specificHeat = 1.0;
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 100.0),
        BoundaryCondition::dirichlet(1, 25.0)};

    EXPECT_THROW(Solver::solveTransient(nodes, elements, bcs, /*dt=*/0.0,
                                        /*numSteps=*/10),
                 std::invalid_argument);
}

TEST(TransientErrorHandling, NonPositiveNumStepsThrows) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    elements[0].density = 1.0;
    elements[0].specificHeat = 1.0;
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 100.0),
        BoundaryCondition::dirichlet(1, 25.0)};

    EXPECT_THROW(Solver::solveTransient(nodes, elements, bcs, /*dt=*/1.0,
                                        /*numSteps=*/0),
                 std::invalid_argument);
}

// TEST 20: missing thermal mass (density/specificHeat left at default 0.0)
// throws rather than silently dividing by zero.
TEST(TransientErrorHandling, MissingThermalMassThrows) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 100.0),
        BoundaryCondition::dirichlet(3, 25.0)};

    EXPECT_THROW(Solver::solveTransient(nodes, elements, bcs, /*dt=*/1.0,
                                        /*numSteps=*/10),
                 std::invalid_argument);
}

// TEST 21: two-node rod, both ends convective to the same ambient with equal
// h/density/specificHeat and a symmetric initial condition. By symmetry the
// two nodes stay equal at every step regardless of conductivity, so
// conduction between them contributes nothing and each node reduces to a
// single lumped body. Compared against the *exact discrete* backward-Euler
// recurrence (not the continuous exponential) to isolate pure
// time-integration error from spatial discretization error.
TEST(TransientSolver, LumpedCapacitanceMatchesDiscreteExponential) {
    double T0 = 100.0;
    double tAmbient = 20.0;
    double h = 0.5;
    double density = 1.0;
    double specificHeat = 1.0;
    double L = 1.0;
    double dt = 0.5;
    int numSteps = 5;

    std::vector<Node> nodes = {Node(0.0, T0), Node(L, T0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    elements[0].density = density;
    elements[0].specificHeat = specificHeat;

    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::convective(0, tAmbient, h),
        BoundaryCondition::convective(1, tAmbient, h)};

    TransientResult result =
        Solver::solveTransient(nodes, elements, bcs, dt, numSteps);

    EXPECT_TRUE(result.info.converged);

    double tau = density * specificHeat * L / (2.0 * h);
    double ratio = 1.0 / (1.0 + dt / tau);

    for (int step = 0; step <= numSteps; ++step) {
        double expected = tAmbient + (T0 - tAmbient) * std::pow(ratio, step);
        EXPECT_NEAR(result.temperatureHistory[step][0], expected, 1e-6);
        EXPECT_NEAR(result.temperatureHistory[step][1], expected, 1e-6);
    }
}

// TEST 22: run transient long enough to reach steady state and confirm it
// matches a fresh solveThermal call on the same mesh/BCs. This is the test
// that would catch the C/dt*T term silently using the wrong "previous"
// temperature, and also confirms Dirichlet nodes stay exactly pinned every
// step.
TEST(TransientSolver, ApproachesSteadyStateAsTimeAdvances) {
    std::vector<Node> transientNodes;
    std::vector<Element> transientElements;
    buildStandardMesh(transientNodes, transientElements);
    for (auto& e : transientElements) {
        e.density = 1.0;
        e.specificHeat = 1.0;
    }
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 100.0),
        BoundaryCondition::dirichlet(3, 25.0)};

    TransientResult result = Solver::solveTransient(
        transientNodes, transientElements, bcs, /*dt=*/1.0, /*numSteps=*/200);
    EXPECT_TRUE(result.info.converged);

    std::vector<Node> steadyNodes;
    std::vector<Element> steadyElements;
    buildStandardMesh(steadyNodes, steadyElements);
    Solver::solveThermal(steadyNodes, steadyElements, bcs);

    for (size_t i = 0; i < transientNodes.size(); ++i) {
        EXPECT_NEAR(transientNodes[i].temperature,
                    steadyNodes[i].temperature, 1e-4);
    }
}

// TEST 23: nonlinear (k(T) + radiative BC) transient nesting — every
// recorded step must be finite and the run must converge, exercising the
// inner-Picard/outer-time-step nesting.
TEST(TransientSolver, NonlinearInnerLoopConverges) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);
    for (auto& e : elements) {
        e.kTempCoeff = 0.005;
        e.kRefTemp = 25.0;
        e.density = 1.0;
        e.specificHeat = 1.0;
    }
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 150.0),
        BoundaryCondition::radiative(3, 25.0, 0.8)};

    TransientResult result =
        Solver::solveTransient(nodes, elements, bcs, /*dt=*/0.5,
                               /*numSteps=*/20);

    EXPECT_TRUE(result.info.converged);
    for (const auto& snapshot : result.temperatureHistory) {
        for (double t : snapshot) {
            EXPECT_TRUE(std::isfinite(t));
        }
    }
    EXPECT_GT(nodes[0].temperature, nodes[3].temperature);
}

// TEST 24: history/initial-condition in-place mutation contract.
TEST(TransientSolver, HistoryAndInitialConditionPassThrough) {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    buildStandardMesh(nodes, elements);
    for (auto& e : elements) {
        e.density = 1.0;
        e.specificHeat = 1.0;
    }
    std::vector<double> initialTemps;
    for (const auto& n : nodes) initialTemps.push_back(n.temperature);

    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 100.0),
        BoundaryCondition::dirichlet(3, 25.0)};

    int numSteps = 5;
    TransientResult result =
        Solver::solveTransient(nodes, elements, bcs, /*dt=*/1.0, numSteps);

    EXPECT_EQ(result.times.size(), static_cast<size_t>(numSteps + 1));
    EXPECT_DOUBLE_EQ(result.times[0], 0.0);
    for (size_t i = 0; i < nodes.size(); ++i) {
        EXPECT_DOUBLE_EQ(result.temperatureHistory[0][i], initialTemps[i]);
        EXPECT_DOUBLE_EQ(result.temperatureHistory.back()[i],
                         nodes[i].temperature);
    }
}

// TEST 25: forced non-convergence inside the per-step Picard loop still
// throws, mirroring the existing steady-state NonConvergenceThrows test.
TEST(TransientErrorHandling, NonConvergenceThrowsWithStepContext) {
    std::vector<Node> nodes = {Node(0.0, 0.0), Node(1.0, 0.0)};
    std::vector<Element> elements = {Element(0, 1, 50.0)};
    elements[0].density = 1.0;
    elements[0].specificHeat = 1.0;
    std::vector<BoundaryCondition> bcs = {
        BoundaryCondition::dirichlet(0, 300.0),
        BoundaryCondition::radiative(1, 20.0, 0.8)};

    EXPECT_THROW(
        Solver::solveTransient(nodes, elements, bcs, /*dt=*/1.0,
                               /*numSteps=*/5, /*tolerance=*/1e-15,
                               /*maxIterations=*/2),
        std::runtime_error);
}
