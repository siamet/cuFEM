/**
 * @file ShapeFunctions.hpp
 * @brief Shape functions for finite element basis functions
 *
 * This module provides shape function evaluation for various element types:
 * - Bilinear quadrilaterals (Q1) in 2D
 * - Trilinear hexahedra (H1) in 3D
 */

#pragma once

#include "Types.hpp"
#include <Eigen/Dense>
#include <array>
#include <stdexcept>

namespace cuFEM {

/**
 * @brief Shape functions for bilinear quadrilateral elements (Q1)
 *
 * Reference element: ξ,η ∈ [-1,1] × [-1,1]
 * Node numbering (counterclockwise from bottom-left):
 *   3---2
 *   |   |
 *   0---1
 */
class BilinearQuad {
public:
    static constexpr int numNodes = 4;
    static constexpr int dim = 2;

    /**
     * @brief Evaluate shape functions at a point (ξ, η)
     *
     * Shape functions:
     * N₀ = (1-ξ)(1-η)/4
     * N₁ = (1+ξ)(1-η)/4
     * N₂ = (1+ξ)(1+η)/4
     * N₃ = (1-ξ)(1+η)/4
     *
     * @param xi Local coordinate ξ ∈ [-1,1]
     * @param eta Local coordinate η ∈ [-1,1]
     * @return Array of 4 shape function values
     */
    static std::array<Real, numNodes> eval(Real xi, Real eta) {
        return {
            0.25 * (1.0 - xi) * (1.0 - eta),  // N₀
            0.25 * (1.0 + xi) * (1.0 - eta),  // N₁
            0.25 * (1.0 + xi) * (1.0 + eta),  // N₂
            0.25 * (1.0 - xi) * (1.0 + eta)   // N₃
        };
    }

    /**
     * @brief Evaluate shape function derivatives with respect to local coordinates
     *
     * Returns [∂N/∂ξ, ∂N/∂η] for each of the 4 nodes
     *
     * @param xi Local coordinate ξ ∈ [-1,1]
     * @param eta Local coordinate η ∈ [-1,1]
     * @return Matrix of shape (2, 4) containing derivatives
     */
    static Eigen::Matrix<Real, dim, numNodes> grad(Real xi, Real eta) {
        Eigen::Matrix<Real, dim, numNodes> dN;

        // ∂N/∂ξ (row 0)
        dN(0, 0) = -0.25 * (1.0 - eta);
        dN(0, 1) =  0.25 * (1.0 - eta);
        dN(0, 2) =  0.25 * (1.0 + eta);
        dN(0, 3) = -0.25 * (1.0 + eta);

        // ∂N/∂η (row 1)
        dN(1, 0) = -0.25 * (1.0 - xi);
        dN(1, 1) = -0.25 * (1.0 + xi);
        dN(1, 2) =  0.25 * (1.0 + xi);
        dN(1, 3) =  0.25 * (1.0 - xi);

        return dN;
    }

    /**
     * @brief Compute Jacobian matrix and its determinant
     *
     * J = [∂x/∂ξ  ∂y/∂ξ]   [∂N/∂ξ]
     *     [∂x/∂η  ∂y/∂η] = [∂N/∂η] · [x₀ y₀; x₁ y₁; x₂ y₂; x₃ y₃]ᵀ
     *
     * @param xi Local coordinate ξ
     * @param eta Local coordinate η
     * @param nodeCoords Matrix of node coordinates (2 × 4)
     * @param[out] J Jacobian matrix (2 × 2)
     * @return Jacobian determinant
     * @throws std::runtime_error if determinant is non-positive
     */
    static Real jacobian(Real xi, Real eta,
                        const Eigen::Matrix<Real, dim, numNodes>& nodeCoords,
                        Eigen::Matrix<Real, dim, dim>& J) {
        // Get shape function derivatives
        auto dN = grad(xi, eta);

        // Compute Jacobian: J = dN * nodeCoords^T
        J = dN * nodeCoords.transpose();

        // Compute determinant
        Real detJ = J.determinant();

        if (detJ <= 0.0) {
            throw std::runtime_error("Non-positive Jacobian determinant: " +
                                    std::to_string(detJ));
        }

        return detJ;
    }

    /**
     * @brief Compute shape function derivatives with respect to physical coordinates
     *
     * ∂N/∂x = J⁻¹ · ∂N/∂ξ
     *
     * @param xi Local coordinate ξ
     * @param eta Local coordinate η
     * @param nodeCoords Matrix of node coordinates (2 × 4)
     * @return Matrix (2 × 4) containing [∂N/∂x; ∂N/∂y]
     */
    static Eigen::Matrix<Real, dim, numNodes> gradPhysical(
        Real xi, Real eta,
        const Eigen::Matrix<Real, dim, numNodes>& nodeCoords) {

        Eigen::Matrix<Real, dim, dim> J;
        jacobian(xi, eta, nodeCoords, J);

        // Get local derivatives
        auto dN_local = grad(xi, eta);

        // Transform to physical coordinates: dN_physical = J^{-1} * dN_local
        return J.inverse() * dN_local;
    }
};

/**
 * @brief Shape functions for trilinear hexahedral elements (H1)
 *
 * Reference element: ξ,η,ζ ∈ [-1,1]³
 * Node numbering (bottom face 0-3, top face 4-7):
 *       7---6
 *      /|  /|
 *     4---5 |
 *     | 3-|-2
 *     |/  |/
 *     0---1
 */
class TrilinearHex {
public:
    static constexpr int numNodes = 8;
    static constexpr int dim = 3;

    /**
     * @brief Evaluate shape functions at a point (ξ, η, ζ)
     *
     * @param xi Local coordinate ξ ∈ [-1,1]
     * @param eta Local coordinate η ∈ [-1,1]
     * @param zeta Local coordinate ζ ∈ [-1,1]
     * @return Array of 8 shape function values
     */
    static std::array<Real, numNodes> eval(Real xi, Real eta, Real zeta) {
        return {
            0.125 * (1.0 - xi) * (1.0 - eta) * (1.0 - zeta),  // N₀
            0.125 * (1.0 + xi) * (1.0 - eta) * (1.0 - zeta),  // N₁
            0.125 * (1.0 + xi) * (1.0 + eta) * (1.0 - zeta),  // N₂
            0.125 * (1.0 - xi) * (1.0 + eta) * (1.0 - zeta),  // N₃
            0.125 * (1.0 - xi) * (1.0 - eta) * (1.0 + zeta),  // N₄
            0.125 * (1.0 + xi) * (1.0 - eta) * (1.0 + zeta),  // N₅
            0.125 * (1.0 + xi) * (1.0 + eta) * (1.0 + zeta),  // N₆
            0.125 * (1.0 - xi) * (1.0 + eta) * (1.0 + zeta)   // N₇
        };
    }

    /**
     * @brief Evaluate shape function derivatives with respect to local coordinates
     *
     * @param xi Local coordinate ξ
     * @param eta Local coordinate η
     * @param zeta Local coordinate ζ
     * @return Matrix (3 × 8) containing [∂N/∂ξ; ∂N/∂η; ∂N/∂ζ]
     */
    static Eigen::Matrix<Real, dim, numNodes> grad(Real xi, Real eta, Real zeta) {
        Eigen::Matrix<Real, dim, numNodes> dN;

        // ∂N/∂ξ (row 0)
        dN(0, 0) = -0.125 * (1.0 - eta) * (1.0 - zeta);
        dN(0, 1) =  0.125 * (1.0 - eta) * (1.0 - zeta);
        dN(0, 2) =  0.125 * (1.0 + eta) * (1.0 - zeta);
        dN(0, 3) = -0.125 * (1.0 + eta) * (1.0 - zeta);
        dN(0, 4) = -0.125 * (1.0 - eta) * (1.0 + zeta);
        dN(0, 5) =  0.125 * (1.0 - eta) * (1.0 + zeta);
        dN(0, 6) =  0.125 * (1.0 + eta) * (1.0 + zeta);
        dN(0, 7) = -0.125 * (1.0 + eta) * (1.0 + zeta);

        // ∂N/∂η (row 1)
        dN(1, 0) = -0.125 * (1.0 - xi) * (1.0 - zeta);
        dN(1, 1) = -0.125 * (1.0 + xi) * (1.0 - zeta);
        dN(1, 2) =  0.125 * (1.0 + xi) * (1.0 - zeta);
        dN(1, 3) =  0.125 * (1.0 - xi) * (1.0 - zeta);
        dN(1, 4) = -0.125 * (1.0 - xi) * (1.0 + zeta);
        dN(1, 5) = -0.125 * (1.0 + xi) * (1.0 + zeta);
        dN(1, 6) =  0.125 * (1.0 + xi) * (1.0 + zeta);
        dN(1, 7) =  0.125 * (1.0 - xi) * (1.0 + zeta);

        // ∂N/∂ζ (row 2)
        dN(2, 0) = -0.125 * (1.0 - xi) * (1.0 - eta);
        dN(2, 1) = -0.125 * (1.0 + xi) * (1.0 - eta);
        dN(2, 2) = -0.125 * (1.0 + xi) * (1.0 + eta);
        dN(2, 3) = -0.125 * (1.0 - xi) * (1.0 + eta);
        dN(2, 4) =  0.125 * (1.0 - xi) * (1.0 - eta);
        dN(2, 5) =  0.125 * (1.0 + xi) * (1.0 - eta);
        dN(2, 6) =  0.125 * (1.0 + xi) * (1.0 + eta);
        dN(2, 7) =  0.125 * (1.0 - xi) * (1.0 + eta);

        return dN;
    }

    /**
     * @brief Compute Jacobian matrix and its determinant
     *
     * @param xi Local coordinate ξ
     * @param eta Local coordinate η
     * @param zeta Local coordinate ζ
     * @param nodeCoords Matrix of node coordinates (3 × 8)
     * @param[out] J Jacobian matrix (3 × 3)
     * @return Jacobian determinant
     * @throws std::runtime_error if determinant is non-positive
     */
    static Real jacobian(Real xi, Real eta, Real zeta,
                        const Eigen::Matrix<Real, dim, numNodes>& nodeCoords,
                        Eigen::Matrix<Real, dim, dim>& J) {
        auto dN = grad(xi, eta, zeta);
        J = dN * nodeCoords.transpose();

        Real detJ = J.determinant();
        if (detJ <= 0.0) {
            throw std::runtime_error("Non-positive Jacobian determinant: " +
                                    std::to_string(detJ));
        }

        return detJ;
    }

    /**
     * @brief Compute shape function derivatives with respect to physical coordinates
     *
     * @param xi Local coordinate ξ
     * @param eta Local coordinate η
     * @param zeta Local coordinate ζ
     * @param nodeCoords Matrix of node coordinates (3 × 8)
     * @return Matrix (3 × 8) containing [∂N/∂x; ∂N/∂y; ∂N/∂z]
     */
    static Eigen::Matrix<Real, dim, numNodes> gradPhysical(
        Real xi, Real eta, Real zeta,
        const Eigen::Matrix<Real, dim, numNodes>& nodeCoords) {

        Eigen::Matrix<Real, dim, dim> J;
        jacobian(xi, eta, zeta, nodeCoords, J);

        auto dN_local = grad(xi, eta, zeta);
        return J.inverse() * dN_local;
    }
};

} // namespace cuFEM
