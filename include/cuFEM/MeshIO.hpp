#pragma once

#include "cuFEM/Mesh.hpp"
#include "cuFEM/Types.hpp"
#include <string>
#include <vector>

namespace cuFEM {

/**
 * @brief Mesh input/output utilities
 *
 * Provides functions for reading and writing mesh files in various formats.
 * Currently supports VTK legacy format for visualization in ParaView.
 */
class MeshIO {
public:
    /**
     * @brief Export mesh to VTK legacy ASCII format
     *
     * Creates a .vtk file suitable for visualization in ParaView or VisIt.
     * Includes node coordinates, element connectivity, and optionally
     * element volumes and boundary node markers.
     *
     * @param mesh Mesh to export
     * @param filename Output filename (should end with .vtk)
     * @param include_volumes If true, export element volumes as cell data
     * @throws std::runtime_error If file cannot be opened or mesh is invalid
     *
     * @note Supported element types:
     *   - 3 nodes: Triangle (VTK_TRIANGLE)
     *   - 4 nodes: Quad/Tet (VTK_QUAD or VTK_TETRA based on dimension)
     *   - 8 nodes: Hexahedron (VTK_HEXAHEDRON)
     */
    static void exportVTK(const Mesh& mesh, const std::string& filename,
                          bool include_volumes = true);

    /**
     * @brief Export mesh with additional field data
     *
     * @param mesh Mesh to export
     * @param filename Output filename
     * @param point_data Map of point data fields (name -> values)
     * @param cell_data Map of cell data fields (name -> values)
     * @throws std::runtime_error If file cannot be opened or data size mismatch
     */
    static void exportVTKWithFields(
        const Mesh& mesh,
        const std::string& filename,
        const std::vector<std::pair<std::string, std::vector<Real>>>& point_data = {},
        const std::vector<std::pair<std::string, std::vector<Real>>>& cell_data = {});

    /**
     * @brief Import mesh from Gmsh format (.msh)
     *
     * @param filename Input filename
     * @return UniquePtr<Mesh> Loaded mesh
     * @throws std::runtime_error If file cannot be opened or format unsupported
     *
     * @note Planned for future implementation
     */
    static UniquePtr<Mesh> importGmsh(const std::string& filename);

private:
    // VTK cell type codes
    enum VTKCellType {
        VTK_VERTEX = 1,
        VTK_LINE = 3,
        VTK_TRIANGLE = 5,
        VTK_QUAD = 9,
        VTK_TETRA = 10,
        VTK_HEXAHEDRON = 12
    };

    // Helper to determine VTK cell type from mesh element
    static VTKCellType getCellType(int nodes_per_element, int dimension);

    // Helper to write VTK header
    static void writeVTKHeader(std::ofstream& file, const std::string& title);

    // Helper to write point coordinates
    static void writeVTKPoints(std::ofstream& file, const Mesh& mesh);

    // Helper to write cell connectivity
    static void writeVTKCells(std::ofstream& file, const Mesh& mesh);

    // Helper to write cell types
    static void writeVTKCellTypes(std::ofstream& file, const Mesh& mesh);

    // Helper to write scalar field data
    static void writeVTKScalarData(std::ofstream& file,
                                   const std::string& name,
                                   const std::vector<Real>& data,
                                   bool is_point_data);
};

} // namespace cuFEM
