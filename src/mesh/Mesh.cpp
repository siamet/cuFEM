#include "cuFEM/Mesh.hpp"
#include <Eigen/Dense>
#include <stdexcept>
#include <cmath>

namespace cuFEM {

Mesh::Mesh(int n_nodes, int n_elements, int nodes_per_element)
    : n_nodes_(n_nodes),
      n_elements_(n_elements),
      nodes_per_element_(nodes_per_element),
      dimension_(0) {

    // Input validation
    if (n_nodes <= 0) {
        throw std::invalid_argument("Number of nodes must be positive");
    }
    if (n_elements <= 0) {
        throw std::invalid_argument("Number of elements must be positive");
    }
    if (nodes_per_element <= 0) {
        throw std::invalid_argument("Nodes per element must be positive");
    }

    // Validate element type based on nodes per element
    if (nodes_per_element != 3 && nodes_per_element != 4 &&
        nodes_per_element != 6 && nodes_per_element != 8) {
        throw std::invalid_argument(
            "Unsupported element type. Nodes per element must be 3, 4, 6, or 8");
    }

    // Allocate element connectivity matrix
    elements_.resize(n_elements, nodes_per_element);
    elements_.setZero();

    // Reserve space for boundary nodes and element volumes
    boundary_nodes_.reserve(n_nodes / 4); // Estimate: ~25% nodes on boundary
    element_volumes_.resize(n_elements, 0.0);
}

void Mesh::computeElementVolumes() {
    if (nodes_.rows() == 0 || nodes_.cols() == 0) {
        throw std::runtime_error("Node coordinates not initialized");
    }

    // Infer dimension from node coordinate matrix if not already set
    if (dimension_ == 0) {
        dimension_ = static_cast<int>(nodes_.cols());
    }

    if (dimension_ != 2 && dimension_ != 3) {
        throw std::runtime_error("Only 2D and 3D meshes are supported");
    }

    element_volumes_.resize(n_elements_);

    for (int e = 0; e < n_elements_; ++e) {
        if (dimension_ == 2) {
            element_volumes_[e] = computeElement2DArea(e);
        } else {
            element_volumes_[e] = computeElement3DVolume(e);
        }

        // Validate positive volume
        if (element_volumes_[e] <= 0.0) {
            throw std::runtime_error(
                "Element " + std::to_string(e) + " has non-positive volume/area: " +
                std::to_string(element_volumes_[e]));
        }
    }
}

Real Mesh::computeElement2DArea(int element_idx) const {
    const int npe = nodes_per_element_;

    if (npe == 3) {
        // Triangle: use cross product formula
        // Area = 0.5 * |AB x AC|
        const auto& conn = elements_.row(element_idx);

        Eigen::Vector2d v0 = nodes_.row(conn[0]).head<2>();
        Eigen::Vector2d v1 = nodes_.row(conn[1]).head<2>();
        Eigen::Vector2d v2 = nodes_.row(conn[2]).head<2>();

        Eigen::Vector2d AB = v1 - v0;
        Eigen::Vector2d AC = v2 - v0;

        // 2D cross product magnitude
        Real area = 0.5 * std::abs(AB.x() * AC.y() - AB.y() * AC.x());
        return area;

    } else if (npe == 4) {
        // Quadrilateral: use shoelace formula (Gauss area formula)
        // Area = 0.5 * |sum(x_i * (y_{i+1} - y_{i-1}))|
        const auto& conn = elements_.row(element_idx);

        Real area = 0.0;
        for (int i = 0; i < 4; ++i) {
            int i_next = (i + 1) % 4;
            int i_prev = (i + 3) % 4;

            Real x_i = nodes_(conn[i], 0);
            Real y_next = nodes_(conn[i_next], 1);
            Real y_prev = nodes_(conn[i_prev], 1);

            area += x_i * (y_next - y_prev);
        }
        return 0.5 * std::abs(area);

    } else {
        throw std::runtime_error(
            "Unsupported 2D element type with " + std::to_string(npe) + " nodes");
    }
}

Real Mesh::computeElement3DVolume(int element_idx) const {
    const int npe = nodes_per_element_;

    if (npe == 4) {
        // Tetrahedron: V = 1/6 * |det([v1-v0, v2-v0, v3-v0])|
        const auto& conn = elements_.row(element_idx);

        Eigen::Vector3d v0 = nodes_.row(conn[0]).head<3>();
        Eigen::Vector3d v1 = nodes_.row(conn[1]).head<3>();
        Eigen::Vector3d v2 = nodes_.row(conn[2]).head<3>();
        Eigen::Vector3d v3 = nodes_.row(conn[3]).head<3>();

        Eigen::Matrix3d mat;
        mat.col(0) = v1 - v0;
        mat.col(1) = v2 - v0;
        mat.col(2) = v3 - v0;

        Real volume = std::abs(mat.determinant()) / 6.0;
        return volume;

    } else if (npe == 8) {
        // Hexahedron: approximate as sum of tetrahedra
        // Split hex into 5 or 6 tets and sum volumes
        // For simplicity, use a basic decomposition
        const auto& conn = elements_.row(element_idx);

        // Get all 8 vertices
        std::vector<Eigen::Vector3d> verts(8);
        for (int i = 0; i < 8; ++i) {
            verts[i] = nodes_.row(conn[i]).head<3>();
        }

        // Decompose into 5 tetrahedra (one common decomposition)
        // Tets: (0,1,3,4), (1,2,3,6), (1,4,5,6), (3,4,6,7), (1,3,4,6)
        auto tetVolume = [](const Eigen::Vector3d& v0, const Eigen::Vector3d& v1,
                           const Eigen::Vector3d& v2, const Eigen::Vector3d& v3) {
            Eigen::Matrix3d mat;
            mat.col(0) = v1 - v0;
            mat.col(1) = v2 - v0;
            mat.col(2) = v3 - v0;
            return std::abs(mat.determinant()) / 6.0;
        };

        Real volume = 0.0;
        volume += tetVolume(verts[0], verts[1], verts[3], verts[4]);
        volume += tetVolume(verts[1], verts[2], verts[3], verts[6]);
        volume += tetVolume(verts[1], verts[4], verts[5], verts[6]);
        volume += tetVolume(verts[3], verts[4], verts[6], verts[7]);
        volume += tetVolume(verts[1], verts[3], verts[4], verts[6]);

        return volume;

    } else {
        throw std::runtime_error(
            "Unsupported 3D element type with " + std::to_string(npe) + " nodes");
    }
}

} // namespace cuFEM
