#include <boost/program_options.hpp>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "Element.h"
#include "Element2D.h"
#include "Element3D.h"
#include "HDF5Manager.h"
#include "Mesh2D.h"
#include "Mesh3D.h"
#include "Node.h"
#include "Node2D.h"
#include "Node3D.h"
#include "Solver.h"
#include "Solver2D.h"
#include "Solver3D.h"

namespace po = boost::program_options;

namespace {

BCType parseColdBcType(const std::string& s) {
    if (s == "dirichlet") return BCType::Dirichlet;
    if (s == "convective") return BCType::Convective;
    if (s == "radiative") return BCType::Radiative;
    throw std::invalid_argument(
        "Invalid --cold-bc-type '" + s +
        "'; expected dirichlet, convective, or radiative.");
}

const char* bcTypeName(BCType type) {
    switch (type) {
        case BCType::Dirichlet: return "dirichlet";
        case BCType::Convective: return "convective";
        case BCType::Radiative: return "radiative";
    }
    return "unknown";
}

BoundaryCondition makeColdBc(BCType type, int nodeIndex, double coldEnd,
                             double convH, double emissivity) {
    switch (type) {
        case BCType::Convective:
            return BoundaryCondition::convective(nodeIndex, coldEnd, convH);
        case BCType::Radiative:
            return BoundaryCondition::radiative(nodeIndex, coldEnd,
                                                emissivity);
        case BCType::Dirichlet:
        default:
            return BoundaryCondition::dirichlet(nodeIndex, coldEnd);
    }
}

// Shared CLI-side boundary condition selector, used by both --dim 2 (edges)
// and --dim 3 (faces). "insulated" has no Solver2D/Solver3D counterpart --
// it simply means the side/face is omitted from the BC list entirely.
enum class CliSideBc { Dirichlet, Convective, Insulated };

CliSideBc parseSideBcType(const std::string& s) {
    if (s == "dirichlet") return CliSideBc::Dirichlet;
    if (s == "convective") return CliSideBc::Convective;
    if (s == "insulated") return CliSideBc::Insulated;
    throw std::invalid_argument(
        "Invalid boundary condition type '" + s +
        "'; expected dirichlet, convective, or insulated.");
}

const char* sideBcTypeName(CliSideBc type) {
    switch (type) {
        case CliSideBc::Dirichlet: return "dirichlet";
        case CliSideBc::Convective: return "convective";
        case CliSideBc::Insulated: return "insulated";
    }
    return "unknown";
}

void addSideBcIfNeeded(std::vector<EdgeBoundaryCondition>& edgeBCs, Side side,
                       CliSideBc type, double value, double h) {
    switch (type) {
        case CliSideBc::Dirichlet:
            edgeBCs.push_back(EdgeBoundaryCondition::dirichlet(side, value));
            break;
        case CliSideBc::Convective:
            edgeBCs.push_back(
                EdgeBoundaryCondition::convective(side, value, h));
            break;
        case CliSideBc::Insulated:
            break;
    }
}

void addFaceBcIfNeeded(std::vector<FaceBoundaryCondition>& faceBCs, Face face,
                       CliSideBc type, double value, double h) {
    switch (type) {
        case CliSideBc::Dirichlet:
            faceBCs.push_back(FaceBoundaryCondition::dirichlet(face, value));
            break;
        case CliSideBc::Convective:
            faceBCs.push_back(
                FaceBoundaryCondition::convective(face, value, h));
            break;
        case CliSideBc::Insulated:
            break;
    }
}

int run1D(const po::variables_map& vm) {
    int numNodes = vm["nodes"].as<int>();
    double rodLength = vm["length"].as<double>();
    double conductivity = vm["conductivity"].as<double>();
    double hotEnd = vm["hot-end"].as<double>();
    double coldEnd = vm["cold-end"].as<double>();
    std::string coldBcTypeStr = vm["cold-bc-type"].as<std::string>();
    double convH = vm["conv-h"].as<double>();
    double emissivity = vm["emissivity"].as<double>();
    double heatGen = vm["heat-gen"].as<double>();
    double kTempCoeff = vm["k-temp-coeff"].as<double>();
    double kRefTemp = vm["k-ref-temp"].as<double>();
    int maxIter = vm["max-iter"].as<int>();
    double tolerance = vm["tolerance"].as<double>();
    double dt = vm["dt"].as<double>();
    int numSteps = vm["num-steps"].as<int>();
    double density = vm["density"].as<double>();
    double specificHeat = vm["specific-heat"].as<double>();
    double initialTemp = vm["initial-temp"].as<double>();
    std::string output = vm["output"].as<std::string>();

    bool jsonMode = vm.count("json") > 0;
    bool transientMode = vm.count("transient") > 0;

    try {
        BCType coldBcType = parseColdBcType(coldBcTypeStr);

        std::vector<Node> nodes;
        for (int i = 0; i < numNodes; i++) {
            double pos = (static_cast<double>(i) / (numNodes - 1)) * rodLength;
            nodes.push_back(Node(pos, transientMode ? initialTemp : 0.0));
        }
        std::vector<Element> elements;
        for (int i = 0; i < numNodes - 1; i++) {
            Element element(i, i + 1, conductivity);
            element.heatGeneration = heatGen;
            element.kTempCoeff = kTempCoeff;
            element.kRefTemp = kRefTemp;
            element.density = density;
            element.specificHeat = specificHeat;
            elements.push_back(element);
        }

        BoundaryCondition coldBc = makeColdBc(coldBcType, numNodes - 1,
                                              coldEnd, convH, emissivity);

        std::vector<BoundaryCondition> bcs = {
            BoundaryCondition::dirichlet(0, hotEnd), coldBc};

        if (transientMode) {
            TransientResult result = Solver::solveTransient(
                nodes, elements, bcs, dt, numSteps, tolerance, maxIter);
            SolveInfo& info = result.info;

            if (jsonMode) {
                std::cout << "{\n";
                std::cout << "  \"parameters\": {\n";
                std::cout << "    \"nodes\": " << numNodes << ",\n";
                std::cout << "    \"length\": " << rodLength << ",\n";
                std::cout << "    \"conductivity\": " << conductivity << ",\n";
                std::cout << "    \"hotEnd\": " << hotEnd << ",\n";
                std::cout << "    \"coldEnd\": " << coldEnd << ",\n";
                std::cout << "    \"coldBcType\": \"" << bcTypeName(coldBcType)
                          << "\",\n";
                std::cout << "    \"ambientTemp\": " << coldEnd << ",\n";
                std::cout << "    \"convH\": " << convH << ",\n";
                std::cout << "    \"emissivity\": " << emissivity << ",\n";
                std::cout << "    \"heatGen\": " << heatGen << ",\n";
                std::cout << "    \"kTempCoeff\": " << kTempCoeff << ",\n";
                std::cout << "    \"kRefTemp\": " << kRefTemp << "\n";
                std::cout << "  },\n";

                std::cout << "  \"nodes\": [\n";
                for (int i = 0; i < (int)nodes.size(); i++) {
                    std::cout << "    {\"id\": " << i
                              << ", \"position\": " << nodes[i].position
                              << ", \"temperature\": " << nodes[i].temperature
                              << "}";
                    if (i < (int)nodes.size() - 1) std::cout << ",";
                    std::cout << "\n";
                }
                std::cout << "  ],\n";

                std::cout << "  \"elements\": [\n";
                for (int i = 0; i < (int)elements.size(); i++) {
                    std::cout << "    {\"id\": " << i << ", \"from\": "
                              << nodes[elements[i].startNodeIdx].position
                              << ", \"to\": "
                              << nodes[elements[i].endNodeIdx].position
                              << ", \"heatFlux\": "
                              << elements[i].calculateHeatFlux(nodes) << "}";
                    if (i < (int)elements.size() - 1) std::cout << ",";
                    std::cout << "\n";
                }
                std::cout << "  ],\n";

                std::cout << "  \"solverInfo\": {\n";
                std::cout << "    \"converged\": "
                          << (info.converged ? "true" : "false") << ",\n";
                std::cout << "    \"iterations\": " << info.iterations
                          << ",\n";
                std::cout << "    \"finalDeltaT\": " << info.finalDeltaT
                          << "\n";
                std::cout << "  },\n";

                std::cout << "  \"transient\": {\n";
                std::cout << "    \"dt\": " << dt << ",\n";
                std::cout << "    \"numSteps\": " << numSteps << ",\n";
                std::cout << "    \"initialTemp\": " << initialTemp << ",\n";
                std::cout << "    \"density\": " << density << ",\n";
                std::cout << "    \"specificHeat\": " << specificHeat
                          << ",\n";
                std::cout << "    \"history\": [\n";
                for (size_t s = 0; s < result.times.size(); ++s) {
                    std::cout << "      {\"time\": " << result.times[s]
                              << ", \"temperatures\": [";
                    for (size_t i = 0; i < result.temperatureHistory[s].size();
                         ++i) {
                        std::cout << result.temperatureHistory[s][i];
                        if (i + 1 < result.temperatureHistory[s].size())
                            std::cout << ", ";
                    }
                    std::cout << "]}"
                              << (s + 1 < result.times.size() ? "," : "")
                              << "\n";
                }
                std::cout << "    ]\n  }\n}" << std::endl;
            } else {
                std::cout << "\n--- Simulation Parameters ---" << std::endl;
                std::cout << "Nodes       : " << numNodes << std::endl;
                std::cout << "Length      : " << rodLength << " m"
                          << std::endl;
                std::cout << "Conductivity: " << conductivity << " W/m·K"
                          << std::endl;
                std::cout << "Hot end     : " << hotEnd << " C" << std::endl;
                std::cout << "Cold end    : " << coldEnd << " C ("
                          << bcTypeName(coldBcType) << ")" << std::endl;
                std::cout << "Transient   : " << numSteps << " steps, dt="
                          << dt << "s, total time=" << numSteps * dt << "s"
                          << std::endl;

                std::cout << "\n--- Final State (After Transient Solve) ---"
                          << std::endl;
                for (auto& node : nodes) {
                    node.printInfo();
                }
                std::cout << "\nConverged: " << (info.converged ? "yes" : "no")
                          << " (" << info.iterations << " iteration(s), "
                          << "final change " << info.finalDeltaT << ")"
                          << std::endl;

                HDF5Manager::saveTransientResults(
                    output, nodes, result.times, result.temperatureHistory);
            }

            return 0;
        }

        SolveInfo info =
            Solver::solveThermal(nodes, elements, bcs, tolerance, maxIter);

        if (jsonMode) {
            std::cout << "{\n";
            std::cout << "  \"parameters\": {\n";
            std::cout << "    \"nodes\": " << numNodes << ",\n";
            std::cout << "    \"length\": " << rodLength << ",\n";
            std::cout << "    \"conductivity\": " << conductivity << ",\n";
            std::cout << "    \"hotEnd\": " << hotEnd << ",\n";
            std::cout << "    \"coldEnd\": " << coldEnd << ",\n";
            std::cout << "    \"coldBcType\": \"" << bcTypeName(coldBcType)
                      << "\",\n";
            std::cout << "    \"ambientTemp\": " << coldEnd << ",\n";
            std::cout << "    \"convH\": " << convH << ",\n";
            std::cout << "    \"emissivity\": " << emissivity << ",\n";
            std::cout << "    \"heatGen\": " << heatGen << ",\n";
            std::cout << "    \"kTempCoeff\": " << kTempCoeff << ",\n";
            std::cout << "    \"kRefTemp\": " << kRefTemp << "\n";
            std::cout << "  },\n";

            std::cout << "  \"nodes\": [\n";
            for (int i = 0; i < (int)nodes.size(); i++) {
                std::cout << "    {\"id\": " << i
                          << ", \"position\": " << nodes[i].position
                          << ", \"temperature\": " << nodes[i].temperature
                          << "}";
                if (i < (int)nodes.size() - 1) std::cout << ",";
                std::cout << "\n";
            }
            std::cout << "  ],\n";

            std::cout << "  \"elements\": [\n";
            for (int i = 0; i < (int)elements.size(); i++) {
                std::cout << "    {\"id\": " << i << ", \"from\": "
                          << nodes[elements[i].startNodeIdx].position
                          << ", \"to\": "
                          << nodes[elements[i].endNodeIdx].position
                          << ", \"heatFlux\": "
                          << elements[i].calculateHeatFlux(nodes) << "}";
                if (i < (int)elements.size() - 1) std::cout << ",";
                std::cout << "\n";
            }
            std::cout << "  ],\n";

            std::cout << "  \"solverInfo\": {\n";
            std::cout << "    \"converged\": "
                      << (info.converged ? "true" : "false") << ",\n";
            std::cout << "    \"iterations\": " << info.iterations << ",\n";
            std::cout << "    \"finalDeltaT\": " << info.finalDeltaT << "\n";
            std::cout << "  }\n";
            std::cout << "}" << std::endl;
        } else {
            std::cout << "\n--- Simulation Parameters ---" << std::endl;
            std::cout << "Nodes       : " << numNodes << std::endl;
            std::cout << "Length      : " << rodLength << " m" << std::endl;
            std::cout << "Conductivity: " << conductivity << " W/m·K"
                      << std::endl;
            std::cout << "Hot end     : " << hotEnd << " C" << std::endl;
            std::cout << "Cold end    : " << coldEnd << " C ("
                      << bcTypeName(coldBcType) << ")" << std::endl;

            std::cout << "\n--- Final State (After FEM Solve) ---" << std::endl;
            for (auto& node : nodes) {
                node.printInfo();
            }
            std::cout << "\nConverged: " << (info.converged ? "yes" : "no")
                      << " (" << info.iterations << " iteration(s), "
                      << "final change " << info.finalDeltaT << ")"
                      << std::endl;

            HDF5Manager::saveResults(output, nodes);
        }

    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR] " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

int run2D(const po::variables_map& vm) {
    double conductivity = vm["conductivity"].as<double>();
    std::string output = vm["output"].as<std::string>();
    bool jsonMode = vm.count("json") > 0;

    double width = vm["width"].as<double>();
    double height = vm["height"].as<double>();
    int nx = vm["nx"].as<int>();
    int ny = vm["ny"].as<int>();
    std::string leftBcTypeStr = vm["left-bc-type"].as<std::string>();
    double leftValue = vm["left-value"].as<double>();
    double leftH = vm["left-h"].as<double>();
    std::string rightBcTypeStr = vm["right-bc-type"].as<std::string>();
    double rightValue = vm["right-value"].as<double>();
    double rightH = vm["right-h"].as<double>();
    std::string topBcTypeStr = vm["top-bc-type"].as<std::string>();
    double topValue = vm["top-value"].as<double>();
    double topH = vm["top-h"].as<double>();
    std::string bottomBcTypeStr = vm["bottom-bc-type"].as<std::string>();
    double bottomValue = vm["bottom-value"].as<double>();
    double bottomH = vm["bottom-h"].as<double>();

    try {
        CliSideBc leftType = parseSideBcType(leftBcTypeStr);
        CliSideBc rightType = parseSideBcType(rightBcTypeStr);
        CliSideBc topType = parseSideBcType(topBcTypeStr);
        CliSideBc bottomType = parseSideBcType(bottomBcTypeStr);

        Grid2D grid = Mesh2D::generateRectangularGrid(width, height, nx, ny,
                                                       conductivity);

        std::vector<EdgeBoundaryCondition> edgeBCs;
        addSideBcIfNeeded(edgeBCs, Side::Left, leftType, leftValue, leftH);
        addSideBcIfNeeded(edgeBCs, Side::Right, rightType, rightValue,
                          rightH);
        addSideBcIfNeeded(edgeBCs, Side::Top, topType, topValue, topH);
        addSideBcIfNeeded(edgeBCs, Side::Bottom, bottomType, bottomValue,
                          bottomH);

        SolveInfo2D info = Solver2D::solveThermal2D(
            grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
            grid.topNodes, grid.bottomNodes, edgeBCs);

        if (jsonMode) {
            std::cout << "{\n";
            std::cout << "  \"parameters\": {\n";
            std::cout << "    \"dim\": 2,\n";
            std::cout << "    \"width\": " << width << ",\n";
            std::cout << "    \"height\": " << height << ",\n";
            std::cout << "    \"nx\": " << nx << ",\n";
            std::cout << "    \"ny\": " << ny << ",\n";
            std::cout << "    \"conductivity\": " << conductivity << ",\n";
            std::cout << "    \"boundaryConditions\": {\n";
            std::cout << "      \"left\": {\"type\": \""
                      << sideBcTypeName(leftType)
                      << "\", \"value\": " << leftValue
                      << ", \"h\": " << leftH << "},\n";
            std::cout << "      \"right\": {\"type\": \""
                      << sideBcTypeName(rightType)
                      << "\", \"value\": " << rightValue
                      << ", \"h\": " << rightH << "},\n";
            std::cout << "      \"top\": {\"type\": \""
                      << sideBcTypeName(topType)
                      << "\", \"value\": " << topValue << ", \"h\": " << topH
                      << "},\n";
            std::cout << "      \"bottom\": {\"type\": \""
                      << sideBcTypeName(bottomType)
                      << "\", \"value\": " << bottomValue
                      << ", \"h\": " << bottomH << "}\n";
            std::cout << "    }\n";
            std::cout << "  },\n";

            std::cout << "  \"nodes\": [\n";
            for (size_t i = 0; i < grid.nodes.size(); i++) {
                std::cout << "    {\"id\": " << i
                          << ", \"x\": " << grid.nodes[i].x
                          << ", \"y\": " << grid.nodes[i].y
                          << ", \"temperature\": "
                          << grid.nodes[i].temperature << "}";
                if (i < grid.nodes.size() - 1) std::cout << ",";
                std::cout << "\n";
            }
            std::cout << "  ],\n";

            std::cout << "  \"elements\": [\n";
            for (size_t i = 0; i < grid.elements.size(); i++) {
                HeatFlux2D q = grid.elements[i].calculateHeatFlux(grid.nodes);
                std::cout << "    {\"id\": " << i << ", \"nodeIds\": ["
                          << grid.elements[i].n1 << ", "
                          << grid.elements[i].n2 << ", "
                          << grid.elements[i].n3
                          << "], \"heatFlux\": {\"qx\": " << q.qx
                          << ", \"qy\": " << q.qy << "}}";
                if (i < grid.elements.size() - 1) std::cout << ",";
                std::cout << "\n";
            }
            std::cout << "  ],\n";

            std::cout << "  \"solverInfo\": {\n";
            std::cout << "    \"converged\": "
                      << (info.converged ? "true" : "false") << ",\n";
            std::cout << "    \"iterations\": " << info.iterations << ",\n";
            std::cout << "    \"finalDeltaT\": " << info.finalDeltaT << "\n";
            std::cout << "  }\n";
            std::cout << "}" << std::endl;
        } else {
            std::cout << "\n--- Simulation Parameters (2D) ---" << std::endl;
            std::cout << "Domain      : " << width << " x " << height << " m"
                      << std::endl;
            std::cout << "Grid        : " << nx << " x " << ny << " nodes"
                      << std::endl;
            std::cout << "Conductivity: " << conductivity << " W/m·K"
                      << std::endl;
            std::cout << "Left        : " << sideBcTypeName(leftType)
                      << std::endl;
            std::cout << "Right       : " << sideBcTypeName(rightType)
                      << std::endl;
            std::cout << "Top         : " << sideBcTypeName(topType)
                      << std::endl;
            std::cout << "Bottom      : " << sideBcTypeName(bottomType)
                      << std::endl;

            std::cout << "\n--- Final State (After 2D FEM Solve) ---"
                      << std::endl;
            for (auto& node : grid.nodes) {
                node.printInfo();
            }
            std::cout << "\nConverged: " << (info.converged ? "yes" : "no")
                      << std::endl;

            HDF5Manager::saveResults2D(output, grid.nodes, grid.elements);
        }
    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR] " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

int run3D(const po::variables_map& vm) {
    double conductivity = vm["conductivity"].as<double>();
    std::string output = vm["output"].as<std::string>();
    bool jsonMode = vm.count("json") > 0;

    double width = vm["width"].as<double>();
    double height = vm["height"].as<double>();
    double depth = vm["depth"].as<double>();
    int nx = vm["nx"].as<int>();
    int ny = vm["ny"].as<int>();
    int nz = vm["nz"].as<int>();

    std::string leftBcTypeStr = vm["left-bc-type"].as<std::string>();
    double leftValue = vm["left-value"].as<double>();
    double leftH = vm["left-h"].as<double>();
    std::string rightBcTypeStr = vm["right-bc-type"].as<std::string>();
    double rightValue = vm["right-value"].as<double>();
    double rightH = vm["right-h"].as<double>();
    std::string frontBcTypeStr = vm["front-bc-type"].as<std::string>();
    double frontValue = vm["front-value"].as<double>();
    double frontH = vm["front-h"].as<double>();
    std::string backBcTypeStr = vm["back-bc-type"].as<std::string>();
    double backValue = vm["back-value"].as<double>();
    double backH = vm["back-h"].as<double>();
    std::string bottomBcTypeStr = vm["bottom-bc-type"].as<std::string>();
    double bottomValue = vm["bottom-value"].as<double>();
    double bottomH = vm["bottom-h"].as<double>();
    std::string topBcTypeStr = vm["top-bc-type"].as<std::string>();
    double topValue = vm["top-value"].as<double>();
    double topH = vm["top-h"].as<double>();

    try {
        CliSideBc leftType = parseSideBcType(leftBcTypeStr);
        CliSideBc rightType = parseSideBcType(rightBcTypeStr);
        CliSideBc frontType = parseSideBcType(frontBcTypeStr);
        CliSideBc backType = parseSideBcType(backBcTypeStr);
        CliSideBc bottomType = parseSideBcType(bottomBcTypeStr);
        CliSideBc topType = parseSideBcType(topBcTypeStr);

        Grid3D grid = Mesh3D::generateBoxGrid(width, height, depth, nx, ny,
                                              nz, conductivity);

        std::vector<FaceBoundaryCondition> faceBCs;
        addFaceBcIfNeeded(faceBCs, Face::Left, leftType, leftValue, leftH);
        addFaceBcIfNeeded(faceBCs, Face::Right, rightType, rightValue,
                          rightH);
        addFaceBcIfNeeded(faceBCs, Face::Front, frontType, frontValue,
                          frontH);
        addFaceBcIfNeeded(faceBCs, Face::Back, backType, backValue, backH);
        addFaceBcIfNeeded(faceBCs, Face::Bottom, bottomType, bottomValue,
                          bottomH);
        addFaceBcIfNeeded(faceBCs, Face::Top, topType, topValue, topH);

        SolveInfo3D info = Solver3D::solveThermal3D(
            grid.nodes, grid.elements, grid.leftNodes, grid.rightNodes,
            grid.frontNodes, grid.backNodes, grid.bottomNodes, grid.topNodes,
            grid.leftTris, grid.rightTris, grid.frontTris, grid.backTris,
            grid.bottomTris, grid.topTris, faceBCs);

        if (jsonMode) {
            std::cout << "{\n";
            std::cout << "  \"parameters\": {\n";
            std::cout << "    \"dim\": 3,\n";
            std::cout << "    \"width\": " << width << ",\n";
            std::cout << "    \"height\": " << height << ",\n";
            std::cout << "    \"depth\": " << depth << ",\n";
            std::cout << "    \"nx\": " << nx << ",\n";
            std::cout << "    \"ny\": " << ny << ",\n";
            std::cout << "    \"nz\": " << nz << ",\n";
            std::cout << "    \"conductivity\": " << conductivity << ",\n";
            std::cout << "    \"boundaryConditions\": {\n";
            std::cout << "      \"left\": {\"type\": \""
                      << sideBcTypeName(leftType)
                      << "\", \"value\": " << leftValue
                      << ", \"h\": " << leftH << "},\n";
            std::cout << "      \"right\": {\"type\": \""
                      << sideBcTypeName(rightType)
                      << "\", \"value\": " << rightValue
                      << ", \"h\": " << rightH << "},\n";
            std::cout << "      \"front\": {\"type\": \""
                      << sideBcTypeName(frontType)
                      << "\", \"value\": " << frontValue
                      << ", \"h\": " << frontH << "},\n";
            std::cout << "      \"back\": {\"type\": \""
                      << sideBcTypeName(backType)
                      << "\", \"value\": " << backValue
                      << ", \"h\": " << backH << "},\n";
            std::cout << "      \"bottom\": {\"type\": \""
                      << sideBcTypeName(bottomType)
                      << "\", \"value\": " << bottomValue
                      << ", \"h\": " << bottomH << "},\n";
            std::cout << "      \"top\": {\"type\": \""
                      << sideBcTypeName(topType)
                      << "\", \"value\": " << topValue << ", \"h\": " << topH
                      << "}\n";
            std::cout << "    }\n";
            std::cout << "  },\n";

            std::cout << "  \"nodes\": [\n";
            for (size_t i = 0; i < grid.nodes.size(); i++) {
                std::cout << "    {\"id\": " << i
                          << ", \"x\": " << grid.nodes[i].x
                          << ", \"y\": " << grid.nodes[i].y
                          << ", \"z\": " << grid.nodes[i].z
                          << ", \"temperature\": "
                          << grid.nodes[i].temperature << "}";
                if (i < grid.nodes.size() - 1) std::cout << ",";
                std::cout << "\n";
            }
            std::cout << "  ],\n";

            std::cout << "  \"elements\": [\n";
            for (size_t i = 0; i < grid.elements.size(); i++) {
                HeatFlux3D q = grid.elements[i].calculateHeatFlux(grid.nodes);
                std::cout << "    {\"id\": " << i << ", \"nodeIds\": ["
                          << grid.elements[i].n1 << ", "
                          << grid.elements[i].n2 << ", "
                          << grid.elements[i].n3 << ", "
                          << grid.elements[i].n4
                          << "], \"heatFlux\": {\"qx\": " << q.qx
                          << ", \"qy\": " << q.qy << ", \"qz\": " << q.qz
                          << "}}";
                if (i < grid.elements.size() - 1) std::cout << ",";
                std::cout << "\n";
            }
            std::cout << "  ],\n";

            std::cout << "  \"solverInfo\": {\n";
            std::cout << "    \"converged\": "
                      << (info.converged ? "true" : "false") << ",\n";
            std::cout << "    \"iterations\": " << info.iterations << ",\n";
            std::cout << "    \"finalDeltaT\": " << info.finalDeltaT << "\n";
            std::cout << "  }\n";
            std::cout << "}" << std::endl;
        } else {
            std::cout << "\n--- Simulation Parameters (3D) ---" << std::endl;
            std::cout << "Domain      : " << width << " x " << height << " x "
                      << depth << " m" << std::endl;
            std::cout << "Grid        : " << nx << " x " << ny << " x " << nz
                      << " nodes" << std::endl;
            std::cout << "Conductivity: " << conductivity << " W/m·K"
                      << std::endl;
            std::cout << "Left        : " << sideBcTypeName(leftType)
                      << std::endl;
            std::cout << "Right       : " << sideBcTypeName(rightType)
                      << std::endl;
            std::cout << "Front       : " << sideBcTypeName(frontType)
                      << std::endl;
            std::cout << "Back        : " << sideBcTypeName(backType)
                      << std::endl;
            std::cout << "Bottom      : " << sideBcTypeName(bottomType)
                      << std::endl;
            std::cout << "Top         : " << sideBcTypeName(topType)
                      << std::endl;

            std::cout << "\n--- Final State (After 3D FEM Solve) ---"
                      << std::endl;
            for (auto& node : grid.nodes) {
                node.printInfo();
            }
            std::cout << "\nConverged: " << (info.converged ? "yes" : "no")
                      << std::endl;

            HDF5Manager::saveResults3D(output, grid.nodes, grid.elements);
        }
    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR] " << e.what() << std::endl;
        return 1;
    }

    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    po::options_description desc("Aircraft Engine FEM Thermal Solver");
    desc.add_options()("help,h", "Show help message")(
        "dim", po::value<int>()->default_value(1),
        "Spatial dimension: 1 (rod), 2 (rectangular plate), or 3 "
        "(rectangular box)")(
        "nodes,n", po::value<int>()->default_value(4), "Number of nodes")(
        "length,l", po::value<double>()->default_value(3.0),
        "Rod length in meters")("conductivity,k",
                                po::value<double>()->default_value(50.0),
                                "Thermal conductivity in W/m.K")(
        "hot-end", po::value<double>()->default_value(100.0),
        "Temperature at hot end in Celsius")(
        "cold-end", po::value<double>()->default_value(25.0),
        "Temperature at cold end in Celsius (used when --cold-bc-type is "
        "dirichlet, or as the ambient temperature otherwise)")(
        "cold-bc-type", po::value<std::string>()->default_value("dirichlet"),
        "Cold-end boundary condition: dirichlet, convective, or radiative")(
        "conv-h", po::value<double>()->default_value(15.0),
        "Convective film coefficient in W/m^2.K (used when --cold-bc-type "
        "is convective)")(
        "emissivity", po::value<double>()->default_value(0.9),
        "Surface emissivity, 0-1 (used when --cold-bc-type is radiative)")(
        "heat-gen", po::value<double>()->default_value(0.0),
        "Uniform internal heat generation per element, W/m")(
        "k-temp-coeff", po::value<double>()->default_value(0.0),
        "Temperature coefficient alpha for k(T) = k*(1 + alpha*(T - Tref))")(
        "k-ref-temp", po::value<double>()->default_value(0.0),
        "Reference temperature Tref for temperature-dependent conductivity")(
        "max-iter", po::value<int>()->default_value(50),
        "Maximum nonlinear (Picard) iterations")(
        "tolerance", po::value<double>()->default_value(1e-6),
        "Nonlinear convergence tolerance on max nodal temperature change")(
        "transient", "Run a backward-Euler transient simulation instead of "
                     "steady-state")(
        "dt", po::value<double>()->default_value(1.0),
        "Transient time step in seconds (used with --transient)")(
        "num-steps", po::value<int>()->default_value(100),
        "Number of transient time steps (used with --transient)")(
        "density", po::value<double>()->default_value(7850.0),
        "Material density in kg/m^3 (used with --transient)")(
        "specific-heat", po::value<double>()->default_value(486.0),
        "Specific heat in J/(kg.K) (used with --transient)")(
        "initial-temp", po::value<double>()->default_value(0.0),
        "Uniform initial temperature in Celsius (used with --transient)")(
        "width", po::value<double>()->default_value(3.0),
        "Domain width in meters (used with --dim 2 or --dim 3)")(
        "height", po::value<double>()->default_value(1.0),
        "Domain height in meters (used with --dim 2 or --dim 3)")(
        "depth", po::value<double>()->default_value(1.0),
        "Domain depth in meters (used with --dim 3)")(
        "nx", po::value<int>()->default_value(4),
        "Number of nodes across the width (used with --dim 2 or --dim 3)")(
        "ny", po::value<int>()->default_value(4),
        "Number of nodes across the height (used with --dim 2 or --dim 3)")(
        "nz", po::value<int>()->default_value(4),
        "Number of nodes across the depth (used with --dim 3)")(
        "left-bc-type", po::value<std::string>()->default_value("dirichlet"),
        "Left-face boundary condition: dirichlet, convective, or insulated "
        "(used with --dim 2 or --dim 3)")(
        "left-value", po::value<double>()->default_value(100.0),
        "Left-face fixed/ambient temperature in Celsius (used with --dim 2 "
        "or --dim 3)")(
        "left-h", po::value<double>()->default_value(15.0),
        "Left-face convective film coefficient (used with --dim 2 or "
        "--dim 3)")(
        "right-bc-type", po::value<std::string>()->default_value("dirichlet"),
        "Right-face boundary condition: dirichlet, convective, or insulated "
        "(used with --dim 2 or --dim 3)")(
        "right-value", po::value<double>()->default_value(25.0),
        "Right-face fixed/ambient temperature in Celsius (used with --dim 2 "
        "or --dim 3)")(
        "right-h", po::value<double>()->default_value(15.0),
        "Right-face convective film coefficient (used with --dim 2 or "
        "--dim 3)")(
        "top-bc-type", po::value<std::string>()->default_value("insulated"),
        "Top-side boundary condition: dirichlet, convective, or insulated "
        "(y-normal edge for --dim 2, z-normal face for --dim 3)")(
        "top-value", po::value<double>()->default_value(0.0),
        "Top-side fixed/ambient temperature in Celsius (used with --dim 2 "
        "or --dim 3)")(
        "top-h", po::value<double>()->default_value(15.0),
        "Top-side convective film coefficient (used with --dim 2 or "
        "--dim 3)")(
        "bottom-bc-type", po::value<std::string>()->default_value("insulated"),
        "Bottom-side boundary condition: dirichlet, convective, or "
        "insulated (y-normal edge for --dim 2, z-normal face for --dim 3)")(
        "bottom-value", po::value<double>()->default_value(0.0),
        "Bottom-side fixed/ambient temperature in Celsius (used with "
        "--dim 2 or --dim 3)")(
        "bottom-h", po::value<double>()->default_value(15.0),
        "Bottom-side convective film coefficient (used with --dim 2 or "
        "--dim 3)")(
        "front-bc-type", po::value<std::string>()->default_value("insulated"),
        "Front-face (y=0) boundary condition: dirichlet, convective, or "
        "insulated (used with --dim 3)")(
        "front-value", po::value<double>()->default_value(0.0),
        "Front-face fixed/ambient temperature in Celsius (used with "
        "--dim 3)")(
        "front-h", po::value<double>()->default_value(15.0),
        "Front-face convective film coefficient (used with --dim 3)")(
        "back-bc-type", po::value<std::string>()->default_value("insulated"),
        "Back-face (y=max) boundary condition: dirichlet, convective, or "
        "insulated (used with --dim 3)")(
        "back-value", po::value<double>()->default_value(0.0),
        "Back-face fixed/ambient temperature in Celsius (used with --dim 3)")(
        "back-h", po::value<double>()->default_value(15.0),
        "Back-face convective film coefficient (used with --dim 3)")(
        "output,o",
        po::value<std::string>()->default_value("simulation_results.h5"),
        "Output HDF5 filename")("json", "Output results as JSON to stdout");

    po::variables_map vm;

    try {
        po::store(po::parse_command_line(argc, argv, desc), vm);
        po::notify(vm);
    } catch (const po::error& e) {
        std::cerr << "[ERROR] " << e.what() << "\n\n";
        std::cout << desc << std::endl;
        return 1;
    }

    if (vm.count("help")) {
        std::cout << desc << std::endl;
        return 0;
    }

    int dim = vm["dim"].as<int>();

    if (dim == 1) return run1D(vm);
    if (dim == 2) return run2D(vm);
    if (dim == 3) return run3D(vm);

    std::cerr << "\n[ERROR] --dim must be 1, 2, or 3" << std::endl;
    return 1;
}
