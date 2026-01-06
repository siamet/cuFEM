#pragma once

#include "cuFEM/Mesh.hpp"
#include "cuFEM/Types.hpp"
#include <memory>

namespace cuFEM {

/**
 * @brief Utility class for generating structured meshes
 *
 * Provides static methods to generate common mesh geometries
 * for testing and simple problems.
 */
class MeshGenerator {
public:
    /**
     * @brief Generate a structured quadrilateral mesh on the unit square [0,1] x [0,1]
     *
     * Creates a uniform grid with nx divisions in x-direction and ny divisions
     * in y-direction. Total elements = nx * ny, total nodes = (nx+1) * (ny+1).
     *
     * Node numbering: row-major order (bottom to top, left to right)
     * Element numbering: row-major order
     *
     * @param nx Number of elements in x-direction (must be > 0)
     * @param ny Number of elements in y-direction (must be > 0)
     * @return UniquePtr<Mesh> Pointer to generated mesh
     * @throws std::invalid_argument If nx or ny <= 0
     *
     * @note Elements are ordered counterclockwise: (i,j), (i+1,j), (i+1,j+1), (i,j+1)
     */
    static UniquePtr<Mesh> UnitSquare(int nx, int ny);

    /**
     * @brief Generate a structured quadrilateral mesh on a rectangular domain
     *
     * @param nx Number of elements in x-direction
     * @param ny Number of elements in y-direction
     * @param xmin Minimum x-coordinate
     * @param xmax Maximum x-coordinate
     * @param ymin Minimum y-coordinate
     * @param ymax Maximum y-coordinate
     * @return UniquePtr<Mesh> Pointer to generated mesh
     * @throws std::invalid_argument If nx or ny <= 0 or invalid domain bounds
     */
    static UniquePtr<Mesh> Rectangle(int nx, int ny,
                                     Real xmin, Real xmax,
                                     Real ymin, Real ymax);

    /**
     * @brief Generate a structured hexahedral mesh on the unit cube [0,1]^3
     *
     * @param nx Number of elements in x-direction
     * @param ny Number of elements in y-direction
     * @param nz Number of elements in z-direction
     * @return UniquePtr<Mesh> Pointer to generated mesh
     * @throws std::invalid_argument If nx, ny, or nz <= 0
     *
     * @note Planned for future implementation
     */
    static UniquePtr<Mesh> UnitCube(int nx, int ny, int nz);

private:
    // Helper to compute node index from grid coordinates (2D)
    static inline int nodeIndex2D(int i, int j, int nx_nodes) {
        return j * nx_nodes + i;
    }

    // Helper to compute node index from grid coordinates (3D)
    static inline int nodeIndex3D(int i, int j, int k, int nx_nodes, int ny_nodes) {
        return k * (nx_nodes * ny_nodes) + j * nx_nodes + i;
    }
};

} // namespace cuFEM
