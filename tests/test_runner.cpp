#include <cmath>
#include <iostream>
#include <vector>

#include "Element.h"
#include "Node.h"
#include "Solver.h"

int totalTests = 0;
int passedTests = 0;

void EXPECT_NEAR(double actual, double expected, double tolerance,
                 const std::string& testName) {
    totalTests++;
    if (std::abs(actual - expected) <= tolerance) {
        std::cout << "[PASS] " << testName << " (Expected: " << expected
                  << ", Got: " << actual << ")" << std::endl;
        passedTests++;
    } else {
        std::cout << "[FAIL] " << testName << " !! REGRESSION DETECTED !!"
                  << std::endl;
        std::cout << "       Expected: " << expected << " but got: " << actual
                  << std::endl;
    }
}

int main() {
    std::cout << "=========================================" << std::endl;
    std::cout << "   RUNNING AUTOMATED FEM THERMAL TESTS   " << std::endl;
    std::cout << "=========================================" << std::endl;

    // TEST 1: Lineer Isı Dağılımı Doğrulaması (Analitik Çözüm Testi)
    // Sınır koşulları: 100C ve 25C. 3 elementli çubukta iç noktalar tam olarak
    // 75C ve 50C olmalıdır.
    std::vector<Node> nodes;
    nodes.push_back(Node(0.0, 0.0));
    nodes.push_back(Node(1.0, 0.0));
    nodes.push_back(Node(2.0, 0.0));
    nodes.push_back(Node(3.0, 0.0));

    double k = 50.0;
    std::vector<Element> elements;
    elements.push_back(Element(0, 1, k));
    elements.push_back(Element(1, 2, k));
    elements.push_back(Element(2, 3, k));

    // Çözücüyü koştur
    std::vector<BoundaryCondition> bcs = {{0, 100.0}, {3, 25.0}};
    Solver::solveThermal(nodes, elements, bcs);

    // Doğrulama Kriterleri (Tolerans: 1e-5 yani virgülden sonra 5 basamak
    // hassasiyet)
    EXPECT_NEAR(nodes[1].temperature, 75.0, 1e-5,
                "Node 1 Temperature Verification");
    EXPECT_NEAR(nodes[2].temperature, 50.0, 1e-5,
                "Node 2 Temperature Verification");

    // TEST 2: Korunum Yasası Testi (Isı Akısı Kararlılığı)
    // Kararlı durumda tüm elementlerdeki ısı akısı eşit olmalıdır (1250.0
    // W/m^2)
    EXPECT_NEAR(elements[0].calculateHeatFlux(nodes), 1250.0, 1e-5,
                "Element 0 Heat Flux Verification");
    EXPECT_NEAR(elements[1].calculateHeatFlux(nodes), 1250.0, 1e-5,
                "Element 1 Heat Flux Verification");
    EXPECT_NEAR(elements[2].calculateHeatFlux(nodes), 1250.0, 1e-5,
                "Element 2 Heat Flux Verification");

    std::cout << "=========================================" << std::endl;
    std::cout << "TEST SUMMARY: " << passedTests << " / " << totalTests
              << " passed." << std::endl;
    std::cout << "=========================================" << std::endl;

    return (passedTests == totalTests) ? 0 : 1;
}