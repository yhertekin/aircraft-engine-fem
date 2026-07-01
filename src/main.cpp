#include <boost/program_options.hpp>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "Element.h"
#include "HDF5Manager.h"
#include "Node.h"
#include "Solver.h"

namespace po = boost::program_options;

int main(int argc, char* argv[]) {
    po::options_description desc("Aircraft Engine FEM Thermal Solver");
    desc.add_options()("help, h", "Show help message")(
        "nodes, n", po::value<int>()->default_value(4), "Number of nodes")(
        "length, l", po::value<double>()->default_value(3.0),
        "Rod length in meters")("conductivity, k",
                                po::value<double>()->default_value(50.0),
                                "Thermal conductivity in W/m.K")(
        "hot-end", po::value<double>()->default_value(100.0),
        "Temperature at hot end in Celsius")(
        "cold-end", po::value<double>()->default_value(25.0),
        "Temperature at cold end in Celsius")(
        "output, o",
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

    int numNodes = vm["nodes"].as<int>();
    double rodLength = vm["length"].as<double>();
    double conductivity = vm["conductivity"].as<double>();
    double hotEnd = vm["hot-end"].as<double>();
    double coldEnd = vm["cold-end"].as<double>();
    std::string output = vm["output"].as<std::string>();

    bool jsonMode = vm.count("json") > 0;

    try {
        std::vector<Node> nodes;
        for (int i = 0; i < numNodes; i++) {
            double pos = (static_cast<double>(i) / (numNodes - 1)) * rodLength;
            nodes.push_back(Node(pos, 0.0));
        }
        std::vector<Element> elements;
        for (int i = 0; i < numNodes - 1; i++) {
            elements.push_back(Element(i, i + 1, conductivity));
        }

        std::vector<BoundaryCondition> bcs = {{0, hotEnd},
                                              {numNodes - 1, coldEnd}};
        Solver::solveThermal(nodes, elements, bcs);

        if (jsonMode) {
            std::cout << "{\n";
            std::cout << "  \"parameters\": {\n";
            std::cout << "    \"nodes\": " << numNodes << ",\n";
            std::cout << "    \"length\": " << rodLength << ",\n";
            std::cout << "    \"conductivity\": " << conductivity << ",\n";
            std::cout << "    \"hotEnd\": " << hotEnd << ",\n";
            std::cout << "    \"coldEnd\": " << coldEnd << "\n";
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
            std::cout << "  ]\n";
            std::cout << "}" << std::endl;
        } else {
            std::cout << "\n--- Simulation Parameters ---" << std::endl;
            std::cout << "Nodes       : " << numNodes << std::endl;
            std::cout << "Length      : " << rodLength << " m" << std::endl;
            std::cout << "Conductivity: " << conductivity << " W/m·K"
                      << std::endl;
            std::cout << "Hot end     : " << hotEnd << " C" << std::endl;
            std::cout << "Cold end    : " << coldEnd << " C" << std::endl;

            std::cout << "\n--- Final State (After FEM Solve) ---" << std::endl;
            for (auto& node : nodes) {
                node.printInfo();
            }

            HDF5Manager::saveResults(output, nodes);
        }

    } catch (const std::exception& e) {
        std::cerr << "\n[ERROR] " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
