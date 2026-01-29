/**
 * @file Assembler.cpp
 * @brief Implementation of CPU assembler
 */

#include "cuFEM/Assembler.hpp"
#include "cuFEM/Logger.hpp"
#include <set>
#include <unordered_map>

namespace cuFEM {

void CPUAssembler::assemble(
    std::function<Real(Real, Real)> source_function,
    const std::vector<BoundaryCondition>& bcs,
    SparseMatrix& K,
    Vector& F) {

    const Index n_nodes = mesh_.numNodes();
    const Index n_elems = mesh_.numElements();

    Logger::info("CPUAssembler: Assembling system for " +
                std::to_string(n_nodes) + " nodes, " +
                std::to_string(n_elems) + " elements");

    // Initialize global system
    K = SparseMatrix(n_nodes, n_nodes);
    F = Vector(n_nodes, 0.0);

    // Build sparsity pattern (for 2D quads, max 9 non-zeros per row)
    std::vector<std::set<Index>> adjacency(n_nodes);

    for (Index e = 0; e < n_elems; ++e) {
        const auto& elem_nodes = mesh_.elements().row(e);
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                adjacency[elem_nodes[i]].insert(elem_nodes[j]);
            }
        }
    }

    // Build CSR structure
    std::vector<Index> row_ptr(n_nodes + 1);
    std::vector<Index> col_indices;
    std::vector<Real> values;

    row_ptr[0] = 0;
    for (Index i = 0; i < n_nodes; ++i) {
        for (Index j : adjacency[i]) {
            col_indices.push_back(j);
        }
        row_ptr[i + 1] = col_indices.size();
    }

    values.resize(col_indices.size(), 0.0);

    // Create sparse matrix structure
    K = SparseMatrix(n_nodes, n_nodes,
                    std::move(row_ptr),
                    std::move(col_indices),
                    std::move(values));

    // Element assembly loop
    for (Index e = 0; e < n_elems; ++e) {
        // Compute element stiffness matrix
        auto K_e = computeElementStiffness2D(e);

        // Compute element load vector
        auto F_e = computeElementLoad2D(e, source_function);

        // Assemble into global system
        const auto& elem_nodes = mesh_.elements().row(e);

        for (int i = 0; i < 4; ++i) {
            Index global_i = elem_nodes[i];

            // Add to load vector
            F[global_i] += F_e[i];

            // Add to stiffness matrix
            for (int j = 0; j < 4; ++j) {
                Index global_j = elem_nodes[j];

                // Find position in CSR structure
                Index row_start = K.rowPtr()[global_i];
                Index row_end = K.rowPtr()[global_i + 1];

                for (Index idx = row_start; idx < row_end; ++idx) {
                    if (K.colIndices()[idx] == global_j) {
                        K.values()[idx] += K_e(i, j);
                        break;
                    }
                }
            }
        }
    }

    // Apply boundary conditions
    applyDirichletBC(bcs, K, F);

    assembled_ = true;
    Logger::info("CPUAssembler: Assembly complete");
}

void CPUAssembler::assembleStiffness(
    const std::vector<BoundaryCondition>& bcs,
    SparseMatrix& K,
    Vector& F) {

    // Use zero source function
    auto zero_source = [](Real x, Real y) { return 0.0; };
    assemble(zero_source, bcs, K, F);
}

Eigen::Matrix<Real, 4, 4> CPUAssembler::computeElementStiffness2D(Index elem_index) {
    Eigen::Matrix<Real, 4, 4> K_e;
    K_e.setZero();

    // Get element node coordinates
    auto node_coords = getElementNodes2D(elem_index);

    // 2×2 Gauss quadrature
    auto qpts = GaussQuad2D::order2x2();

    // Integrate: K_e = ∫ (∇N)^T · (∇N) dΩ
    for (const auto& qp : qpts) {
        Real xi = qp.coords[0];
        Real eta = qp.coords[1];
        Real w = qp.weight;

        // Compute Jacobian and gradients
        Eigen::Matrix<Real, 2, 2> J;
        Real detJ = BilinearQuad::jacobian(xi, eta, node_coords, J);

        // Get shape function gradients in physical coordinates
        auto dN = BilinearQuad::gradPhysical(xi, eta, node_coords);

        // K_e += (∇N)^T · (∇N) * detJ * w
        K_e += dN.transpose() * dN * detJ * w;
    }

    return K_e;
}

Eigen::Vector<Real, 4> CPUAssembler::computeElementLoad2D(
    Index elem_index,
    std::function<Real(Real, Real)> source_function) {

    Eigen::Vector<Real, 4> F_e;
    F_e.setZero();

    auto node_coords = getElementNodes2D(elem_index);

    // 2×2 Gauss quadrature
    auto qpts = GaussQuad2D::order2x2();

    for (const auto& qp : qpts) {
        Real xi = qp.coords[0];
        Real eta = qp.coords[1];
        Real w = qp.weight;

        // Compute physical coordinates
        auto N = BilinearQuad::eval(xi, eta);
        Real x = 0.0, y = 0.0;
        for (int i = 0; i < 4; ++i) {
            x += N[i] * node_coords(0, i);
            y += N[i] * node_coords(1, i);
        }

        // Evaluate source function
        Real f = source_function(x, y);

        // Compute Jacobian determinant
        Eigen::Matrix<Real, 2, 2> J;
        Real detJ = BilinearQuad::jacobian(xi, eta, node_coords, J);

        // F_e += N^T * f * detJ * w
        for (int i = 0; i < 4; ++i) {
            F_e[i] += N[i] * f * detJ * w;
        }
    }

    return F_e;
}

void CPUAssembler::applyDirichletBC(
    const std::vector<BoundaryCondition>& bcs,
    SparseMatrix& K,
    Vector& F) {

    for (const auto& bc : bcs) {
        if (bc.type != BCType::Dirichlet) continue;

        for (size_t i = 0; i < bc.nodes.size(); ++i) {
            Index node = bc.nodes[i];
            Real value = bc.values[i];

            // Modify RHS: F = F - K(:, node) * value
            Index row_start = K.rowPtr()[node];
            Index row_end = K.rowPtr()[node + 1];

            for (Index row = 0; row < K.numRows(); ++row) {
                if (row == node) continue;

                Index row_s = K.rowPtr()[row];
                Index row_e = K.rowPtr()[row + 1];

                for (Index idx = row_s; idx < row_e; ++idx) {
                    if (K.colIndices()[idx] == node) {
                        F[row] -= K.values()[idx] * value;
                        break;
                    }
                }
            }

            // Zero out row and column, set diagonal to 1
            for (Index idx = row_start; idx < row_end; ++idx) {
                Index col = K.colIndices()[idx];
                if (col == node) {
                    K.values()[idx] = 1.0;
                } else {
                    K.values()[idx] = 0.0;
                }
            }

            // Zero out column
            for (Index row = 0; row < K.numRows(); ++row) {
                if (row == node) continue;

                Index rs = K.rowPtr()[row];
                Index re = K.rowPtr()[row + 1];

                for (Index idx = rs; idx < re; ++idx) {
                    if (K.colIndices()[idx] == node) {
                        K.values()[idx] = 0.0;
                        break;
                    }
                }
            }

            // Set RHS
            F[node] = value;
        }
    }
}

Eigen::Matrix<Real, 2, 4> CPUAssembler::getElementNodes2D(Index elem_index) const {
    Eigen::Matrix<Real, 2, 4> coords;

    const auto& elem = mesh_.elements().row(elem_index);
    for (int i = 0; i < 4; ++i) {
        Index node_id = elem[i];
        coords(0, i) = mesh_.nodes()(node_id, 0);  // x
        coords(1, i) = mesh_.nodes()(node_id, 1);  // y
    }

    return coords;
}

} // namespace cuFEM
