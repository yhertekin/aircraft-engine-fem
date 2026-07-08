#ifndef HDF5MANAGER_H
#define HDF5MANAGER_H

#include <vector>
#include <string>
#include <H5Cpp.h>
#include "Node.h"
#include "Node2D.h"
#include "Element2D.h"
#include "Node3D.h"
#include "Element3D.h"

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

    static void saveTransientResults(const std::string& filename,
                                     const std::vector<Node>& nodes,
                                     const std::vector<double>& times,
                                     const std::vector<std::vector<double>>& temperatureHistory) {
        saveResults(filename, nodes);

        H5::H5File file(filename, H5F_ACC_RDWR);

        hsize_t timeDims[1] = {times.size()};
        H5::DataSpace timeSpace(1, timeDims);
        H5::DataSet timeDataset = file.createDataSet("time", H5::PredType::NATIVE_DOUBLE, timeSpace);
        timeDataset.write(times.data(), H5::PredType::NATIVE_DOUBLE);

        hsize_t histDims[2] = {temperatureHistory.size(), nodes.size()};
        H5::DataSpace histSpace(2, histDims);
        H5::DataSet histDataset = file.createDataSet("temperatureHistory", H5::PredType::NATIVE_DOUBLE, histSpace);

        std::vector<double> flat;
        flat.reserve(histDims[0] * histDims[1]);
        for (const auto& row : temperatureHistory) {
            for (double t : row) flat.push_back(t);
        }
        histDataset.write(flat.data(), H5::PredType::NATIVE_DOUBLE);

        std::cout << "\n[HDF5] Transient time history (" << times.size()
                  << " steps) appended to " << filename << std::endl;
    }

    static void saveResults2D(const std::string& filename,
                              const std::vector<Node2D>& nodes,
                              const std::vector<Element2D>& elements) {
        std::vector<double> xs, ys, temperatures;
        for (const auto& node : nodes) {
            xs.push_back(node.x);
            ys.push_back(node.y);
            temperatures.push_back(node.temperature);
        }

        H5::H5File file(filename, H5F_ACC_TRUNC);

        hsize_t nodeDims[1] = {nodes.size()};
        H5::DataSpace nodeSpace(1, nodeDims);

        file.createDataSet("x", H5::PredType::NATIVE_DOUBLE, nodeSpace)
            .write(xs.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("y", H5::PredType::NATIVE_DOUBLE, nodeSpace)
            .write(ys.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("temperatures", H5::PredType::NATIVE_DOUBLE, nodeSpace)
            .write(temperatures.data(), H5::PredType::NATIVE_DOUBLE);

        std::vector<int> elementNodeIds;
        std::vector<double> heatFluxX, heatFluxY;
        elementNodeIds.reserve(elements.size() * 3);
        for (const auto& el : elements) {
            elementNodeIds.push_back(el.n1);
            elementNodeIds.push_back(el.n2);
            elementNodeIds.push_back(el.n3);
            HeatFlux2D q = el.calculateHeatFlux(nodes);
            heatFluxX.push_back(q.qx);
            heatFluxY.push_back(q.qy);
        }

        hsize_t elemNodeDims[2] = {elements.size(), 3};
        H5::DataSpace elemNodeSpace(2, elemNodeDims);
        file.createDataSet("elementNodeIds", H5::PredType::NATIVE_INT, elemNodeSpace)
            .write(elementNodeIds.data(), H5::PredType::NATIVE_INT);

        hsize_t elemDims[1] = {elements.size()};
        H5::DataSpace elemSpace(1, elemDims);
        file.createDataSet("heatFluxX", H5::PredType::NATIVE_DOUBLE, elemSpace)
            .write(heatFluxX.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("heatFluxY", H5::PredType::NATIVE_DOUBLE, elemSpace)
            .write(heatFluxY.data(), H5::PredType::NATIVE_DOUBLE);

        std::cout << "\n[HDF5] 2D simulation results successfully saved to "
                  << filename << std::endl;
    }

    static void saveResults3D(const std::string& filename,
                              const std::vector<Node3D>& nodes,
                              const std::vector<Element3D>& elements) {
        std::vector<double> xs, ys, zs, temperatures;
        for (const auto& node : nodes) {
            xs.push_back(node.x);
            ys.push_back(node.y);
            zs.push_back(node.z);
            temperatures.push_back(node.temperature);
        }

        H5::H5File file(filename, H5F_ACC_TRUNC);

        hsize_t nodeDims[1] = {nodes.size()};
        H5::DataSpace nodeSpace(1, nodeDims);

        file.createDataSet("x", H5::PredType::NATIVE_DOUBLE, nodeSpace)
            .write(xs.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("y", H5::PredType::NATIVE_DOUBLE, nodeSpace)
            .write(ys.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("z", H5::PredType::NATIVE_DOUBLE, nodeSpace)
            .write(zs.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("temperatures", H5::PredType::NATIVE_DOUBLE, nodeSpace)
            .write(temperatures.data(), H5::PredType::NATIVE_DOUBLE);

        std::vector<int> elementNodeIds;
        std::vector<double> heatFluxX, heatFluxY, heatFluxZ;
        elementNodeIds.reserve(elements.size() * 4);
        for (const auto& el : elements) {
            elementNodeIds.push_back(el.n1);
            elementNodeIds.push_back(el.n2);
            elementNodeIds.push_back(el.n3);
            elementNodeIds.push_back(el.n4);
            HeatFlux3D q = el.calculateHeatFlux(nodes);
            heatFluxX.push_back(q.qx);
            heatFluxY.push_back(q.qy);
            heatFluxZ.push_back(q.qz);
        }

        hsize_t elemNodeDims[2] = {elements.size(), 4};
        H5::DataSpace elemNodeSpace(2, elemNodeDims);
        file.createDataSet("elementNodeIds", H5::PredType::NATIVE_INT, elemNodeSpace)
            .write(elementNodeIds.data(), H5::PredType::NATIVE_INT);

        hsize_t elemDims[1] = {elements.size()};
        H5::DataSpace elemSpace(1, elemDims);
        file.createDataSet("heatFluxX", H5::PredType::NATIVE_DOUBLE, elemSpace)
            .write(heatFluxX.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("heatFluxY", H5::PredType::NATIVE_DOUBLE, elemSpace)
            .write(heatFluxY.data(), H5::PredType::NATIVE_DOUBLE);
        file.createDataSet("heatFluxZ", H5::PredType::NATIVE_DOUBLE, elemSpace)
            .write(heatFluxZ.data(), H5::PredType::NATIVE_DOUBLE);

        std::cout << "\n[HDF5] 3D simulation results successfully saved to "
                  << filename << std::endl;
    }
};




#endif