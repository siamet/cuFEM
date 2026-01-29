/**
 * @file Assembler.hpp
 * @brief Base interface for FEM assemblers
 *
 * Assemblers compute element stiffness matrices and assemble them into
 * the global system: K*u = F
 */

#pragma once

#include "Types.hpp"
#include "Mesh.hpp"
#include "SparseMatrix.hpp"
#include "Vector.hpp"
#include "ShapeFunctions.hpp"
#include "Quadrature.hpp"
#include <functional>
#include <vector>

namespace cuFEM {

/**
 * @brief Boundary condition type
 */
enum class BCType {
    Dirichlet,   ///< Essential BC: u = g on boundary
    Neumann      ///< Natural BC: ∂u/∂n = h on boundary
};

/**
 * @brief Boundary condition specification
 */
struct BoundaryCondition {
    BCType type;
    std::vector<Index> nodes;     ///< Node indices where BC applies
    std::vector<Real> values;     ///< BC values at each node

    BoundaryCondition(BCType t, std::vector<Index> n, std::vector<Real> v)
        : type(t), nodes(std::move(n)), values(std::move(v)) {}
};

/**
 * @brief CPU-based FEM assembler for Poisson equation
 *
 * Assembles the system: -∇²u = f
 * Weak form: ∫ ∇φ·∇u dΩ = ∫ φ f dΩ
 *
 * Produces: K*u = F where K is stiffness matrix, F is load vector
 */
class CPUAssembler {
public:
    /**
     * @brief Constructor
     *
     * @param mesh FEM mesh
     */
    explicit CPUAssembler(const Mesh& mesh)
        : mesh_(mesh), assembled_(false) {}

    /**
     * @brief Assemble stiffness matrix and load vector
     *
     * @param source_function Source term f(x,y)
     * @param bcs Boundary conditions
     * @param K Output stiffness matrix
     * @param F Output load vector
     */
    void assemble(std::function<Real(Real, Real)> source_function,
                 const std::vector<BoundaryCondition>& bcs,
                 SparseMatrix& K,
                 Vector& F);

    /**
     * @brief Assemble stiffness matrix only (for zero RHS)
     */
    void assembleStiffness(const std::vector<BoundaryCondition>& bcs,
                          SparseMatrix& K,
                          Vector& F);

private:
    /**
     * @brief Compute element stiffness matrix for 2D quadrilateral
     *
     * K_e = ∫ ∇N^T · ∇N dΩ
     *
     * @param elem_index Element index
     * @return Element stiffness matrix (4×4)
     */
    Eigen::Matrix<Real, 4, 4> computeElementStiffness2D(Index elem_index);

    /**
     * @brief Compute element load vector for 2D quadrilateral
     *
     * F_e = ∫ N^T f dΩ
     *
     * @param elem_index Element index
     * @param source_function Source term f(x,y)
     * @return Element load vector (4×1)
     */
    Eigen::Vector<Real, 4> computeElementLoad2D(
        Index elem_index,
        std::function<Real(Real, Real)> source_function);

    /**
     * @brief Apply Dirichlet boundary conditions
     *
     * Modifies K and F to enforce u_i = g_i at boundary nodes
     * using the elimination method
     */
    void applyDirichletBC(const std::vector<BoundaryCondition>& bcs,
                         SparseMatrix& K,
                         Vector& F);

    /**
     * @brief Get node coordinates for an element
     */
    Eigen::Matrix<Real, 2, 4> getElementNodes2D(Index elem_index) const;

    const Mesh& mesh_;
    bool assembled_;
};

} // namespace cuFEM
