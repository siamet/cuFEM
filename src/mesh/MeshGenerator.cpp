#include "cuFEM/MeshGenerator.hpp"
#include <stdexcept>

namespace cuFEM {

UniquePtr<Mesh> MeshGenerator::UnitSquare(int nx, int ny) {
    return Rectangle(nx, ny, 0.0, 1.0, 0.0, 1.0);
}

UniquePtr<Mesh> MeshGenerator::Rectangle(int nx, int ny,
                                         Real xmin, Real xmax,
                                         Real ymin, Real ymax) {
    // Input validation
    if (nx <= 0 || ny <= 0) {
        throw std::invalid_argument(
            "Number of elements must be positive (nx=" + std::to_string(nx) +
            ", ny=" + std::to_string(ny) + ")");
    }

    if (xmax <= xmin) {
        throw std::invalid_argument(
            "Invalid x-bounds: xmax must be > xmin");
    }

    if (ymax <= ymin) {
        throw std::invalid_argument(
            "Invalid y-bounds: ymax must be > ymin");
    }

    // Calculate mesh dimensions
    const int nx_nodes = nx + 1;
    const int ny_nodes = ny + 1;
    const int n_nodes = nx_nodes * ny_nodes;
    const int n_elements = nx * ny;
    const int nodes_per_element = 4; // Quadrilateral

    // Create mesh
    auto mesh = std::make_unique<Mesh>(n_nodes, n_elements, nodes_per_element);

    // Set node coordinates
    mesh->nodes().resize(n_nodes, 2);

    const Real dx = (xmax - xmin) / nx;
    const Real dy = (ymax - ymin) / ny;

    for (int j = 0; j < ny_nodes; ++j) {
        for (int i = 0; i < nx_nodes; ++i) {
            const int node_id = nodeIndex2D(i, j, nx_nodes);
            const Real x = xmin + i * dx;
            const Real y = ymin + j * dy;

            mesh->nodes()(node_id, 0) = x;
            mesh->nodes()(node_id, 1) = y;
        }
    }

    // Set element connectivity (counterclockwise ordering)
    // Element nodes: (i,j), (i+1,j), (i+1,j+1), (i,j+1)
    for (int j = 0; j < ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            const int elem_id = j * nx + i;

            // Get node indices for element corners
            const int n0 = nodeIndex2D(i,     j,     nx_nodes); // Bottom-left
            const int n1 = nodeIndex2D(i + 1, j,     nx_nodes); // Bottom-right
            const int n2 = nodeIndex2D(i + 1, j + 1, nx_nodes); // Top-right
            const int n3 = nodeIndex2D(i,     j + 1, nx_nodes); // Top-left

            mesh->elements()(elem_id, 0) = n0;
            mesh->elements()(elem_id, 1) = n1;
            mesh->elements()(elem_id, 2) = n2;
            mesh->elements()(elem_id, 3) = n3;
        }
    }

    // Identify boundary nodes
    // Bottom edge (j=0)
    for (int i = 0; i < nx_nodes; ++i) {
        mesh->boundaryNodes().push_back(nodeIndex2D(i, 0, nx_nodes));
    }

    // Right edge (i=nx)
    for (int j = 1; j < ny_nodes; ++j) {
        mesh->boundaryNodes().push_back(nodeIndex2D(nx, j, nx_nodes));
    }

    // Top edge (j=ny)
    for (int i = nx - 1; i >= 0; --i) {
        mesh->boundaryNodes().push_back(nodeIndex2D(i, ny, nx_nodes));
    }

    // Left edge (i=0)
    for (int j = ny - 1; j > 0; --j) {
        mesh->boundaryNodes().push_back(nodeIndex2D(0, j, nx_nodes));
    }

    return mesh;
}

UniquePtr<Mesh> MeshGenerator::UnitCube(int nx, int ny, int nz) {
    // TODO: Implement 3D hexahedral mesh generation
    throw std::runtime_error("UnitCube not yet implemented");
}

} // namespace cuFEM
