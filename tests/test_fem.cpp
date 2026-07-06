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
