#pragma once
#include "Types.hpp"
#include <Eigen/Core>

namespace cuFEM {

    class Mesh {
        public:
        // Constructor
        Mesh(int n_nodes, int n_elements, int nodes_per_element);

        // Accessors
        int numNodes() const { return n_nodes_; }
        int numElements() const { return n_elements_; }
        int nodesPerElement() const { return nodes_per_element_; }

        // Node coordinates (n_nodes x dim)
        Eigen::MatrixXd& nodes() { return nodes_; }
        const Eigen::MatrixXd& nodes() const { return nodes_; }

        // Element connectivity (n_elements x nodes_per_element)
        Eigen::MatrixXi& elements() { return elements_; }
        const Eigen::MatrixXi& elements() const { return elements_; }

        // Boundary conditions
        std::vector<Index>& boundaryNodes() { return boundary_nodes_; }
        const std::vector<Index>& boundaryNodes() const { return boundary_nodes_; }

        // Element volumes/areas accessor
        const std::vector<Real>& elementVolumes() const { return element_volumes_; }

        // Compute element volumes/areas
        void computeElementVolumes();

        private:
        // Helper methods for volume computation
        Real computeElement2DArea(int element_idx) const;
        Real computeElement3DVolume(int element_idx) const;
        int n_nodes_;
        int n_elements_;
        int nodes_per_element_;
        int dimension_;

        Eigen::MatrixXd nodes_;
        Eigen::MatrixXi elements_;
        std::vector<Index> boundary_nodes_;
        std::vector<Real> element_volumes_;
    };
}// namespace cuFEM