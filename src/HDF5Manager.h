#ifndef HDF5MANAGER_H
#define HDF5MANAGER_H

#include <vector>
#include <string>
#include <H5Cpp.h>
#include "Node.h"

class HDF5Manager {
public:
    static void saveResults(const std::string& filename, const std::vector<Node>& nodes) {
        std::vector<double> positions;
        std::vector<double> temperatures;

        for (const auto& node : nodes) {
            positions.push_back(node.position);
            temperatures.push_back(node.temperature);
        }

        H5::H5File file(filename, H5F_ACC_TRUNC);
        
        hsize_t dims[1] = {nodes.size()};
        H5::DataSpace dataspace(1, dims);

        H5::DataSet posDataset = file.createDataSet("positions", H5::PredType::NATIVE_DOUBLE, dataspace);
        posDataset.write(positions.data(), H5::PredType::NATIVE_DOUBLE);

        H5::DataSet tempDataset = file.createDataSet("temperatures", H5::PredType::NATIVE_DOUBLE, dataspace);
        tempDataset.write(temperatures.data(), H5::PredType::NATIVE_DOUBLE);

        std::cout << "\n[HDF5] Simulation results successfully saved to " << filename << std::endl;

    }
};




#endif