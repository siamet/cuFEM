#include "cuFEM/MeshIO.hpp"
#include "cuFEM/Logger.hpp"
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <sstream>

namespace cuFEM {

void MeshIO::exportVTK(const Mesh& mesh, const std::string& filename,
                       bool include_volumes) {
    std::vector<std::pair<std::string, std::vector<Real>>> cell_data;

    if (include_volumes && !mesh.elementVolumes().empty()) {
        cell_data.push_back({"ElementVolume", mesh.elementVolumes()});
    }

    exportVTKWithFields(mesh, filename, {}, cell_data);
}

void MeshIO::exportVTKWithFields(
    const Mesh& mesh,
    const std::string& filename,
    const std::vector<std::pair<std::string, std::vector<Real>>>& point_data,
    const std::vector<std::pair<std::string, std::vector<Real>>>& cell_data) {

    // Validate mesh
    if (mesh.numNodes() == 0 || mesh.numElements() == 0) {
        throw std::runtime_error("Cannot export empty mesh");
    }

    if (mesh.nodes().rows() == 0 || mesh.nodes().cols() == 0) {
        throw std::runtime_error("Mesh nodes not initialized");
    }

    // Validate point data sizes
    for (const auto& field : point_data) {
        if (field.second.size() != static_cast<size_t>(mesh.numNodes())) {
            throw std::runtime_error(
                "Point data size mismatch for field '" + field.first + "'");
        }
    }

    // Validate cell data sizes
    for (const auto& field : cell_data) {
        if (field.second.size() != static_cast<size_t>(mesh.numElements())) {
            throw std::runtime_error(
                "Cell data size mismatch for field '" + field.first + "'");
        }
    }

    // Open file
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + filename);
    }

    // Write VTK file
    Logger::infof("Exporting mesh to VTK: {}", filename);

    writeVTKHeader(file, "cuFEM Mesh");
    writeVTKPoints(file, mesh);
    writeVTKCells(file, mesh);
    writeVTKCellTypes(file, mesh);

    // Write point data
    if (!point_data.empty()) {
        file << "\nPOINT_DATA " << mesh.numNodes() << "\n";
        for (const auto& field : point_data) {
            writeVTKScalarData(file, field.first, field.second, true);
        }
    }

    // Write cell data
    if (!cell_data.empty()) {
        file << "\nCELL_DATA " << mesh.numElements() << "\n";
        for (const auto& field : cell_data) {
            writeVTKScalarData(file, field.first, field.second, false);
        }
    }

    file.close();

    Logger::infof("  Wrote {} nodes, {} elements",
                  mesh.numNodes(), mesh.numElements());
}

UniquePtr<Mesh> MeshIO::importGmsh(const std::string& filename) {
    // TODO: Implement Gmsh import
    throw std::runtime_error("Gmsh import not yet implemented");
}

MeshIO::VTKCellType MeshIO::getCellType(int nodes_per_element, int dimension) {
    if (dimension == 2) {
        switch (nodes_per_element) {
            case 3: return VTK_TRIANGLE;
            case 4: return VTK_QUAD;
            default:
                throw std::runtime_error(
                    "Unsupported 2D element type with " +
                    std::to_string(nodes_per_element) + " nodes");
        }
    } else if (dimension == 3) {
        switch (nodes_per_element) {
            case 4: return VTK_TETRA;
            case 8: return VTK_HEXAHEDRON;
            default:
                throw std::runtime_error(
                    "Unsupported 3D element type with " +
                    std::to_string(nodes_per_element) + " nodes");
        }
    } else {
        throw std::runtime_error("Unsupported mesh dimension: " +
                                std::to_string(dimension));
    }
}

void MeshIO::writeVTKHeader(std::ofstream& file, const std::string& title) {
    file << "# vtk DataFile Version 3.0\n";
    file << title << "\n";
    file << "ASCII\n";
    file << "DATASET UNSTRUCTURED_GRID\n";
}

void MeshIO::writeVTKPoints(std::ofstream& file, const Mesh& mesh) {
    const int n_nodes = mesh.numNodes();
    const int dim = mesh.nodes().cols();

    file << "\nPOINTS " << n_nodes << " double\n";

    for (int i = 0; i < n_nodes; ++i) {
        // Write x, y coordinates
        file << std::scientific << std::setprecision(12);
        file << mesh.nodes()(i, 0) << " " << mesh.nodes()(i, 1) << " ";

        // Write z coordinate (0.0 for 2D)
        if (dim >= 3) {
            file << mesh.nodes()(i, 2);
        } else {
            file << "0.0";
        }
        file << "\n";
    }
}

void MeshIO::writeVTKCells(std::ofstream& file, const Mesh& mesh) {
    const int n_elements = mesh.numElements();
    const int nodes_per_elem = mesh.nodesPerElement();

    // Calculate total size: n_elements * (1 + nodes_per_element)
    const int total_size = n_elements * (1 + nodes_per_elem);

    file << "\nCELLS " << n_elements << " " << total_size << "\n";

    for (int e = 0; e < n_elements; ++e) {
        // Write number of nodes for this element
        file << nodes_per_elem;

        // Write node indices
        for (int n = 0; n < nodes_per_elem; ++n) {
            file << " " << mesh.elements()(e, n);
        }
        file << "\n";
    }
}

void MeshIO::writeVTKCellTypes(std::ofstream& file, const Mesh& mesh) {
    const int n_elements = mesh.numElements();
    const int dim = mesh.nodes().cols();
    const VTKCellType cell_type = getCellType(mesh.nodesPerElement(), dim);

    file << "\nCELL_TYPES " << n_elements << "\n";

    for (int e = 0; e < n_elements; ++e) {
        file << static_cast<int>(cell_type) << "\n";
    }
}

void MeshIO::writeVTKScalarData(std::ofstream& file,
                                const std::string& name,
                                const std::vector<Real>& data,
                                bool is_point_data) {
    file << "SCALARS " << name << " double 1\n";
    file << "LOOKUP_TABLE default\n";

    file << std::scientific << std::setprecision(12);
    for (const Real value : data) {
        file << value << "\n";
    }
}

} // namespace cuFEM
