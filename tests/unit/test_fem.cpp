/**
 * @file test_fem.cpp
 * @brief Unit tests for FEM module (shape functions and quadrature)
 */

#include <gtest/gtest.h>
#include "cuFEM/ShapeFunctions.hpp"
#include "cuFEM/Quadrature.hpp"
#include <cmath>

using namespace cuFEM;

// ============================================================================
// BilinearQuad Shape Functions Tests
// ============================================================================

TEST(BilinearQuad, ShapeFunctionsAtCenter) {
    // At center (0,0), all shape functions should equal 0.25
    auto N = BilinearQuad::eval(0.0, 0.0);

    EXPECT_EQ(N.size(), 4);
    for (int i = 0; i < 4; ++i) {
        EXPECT_NEAR(N[i], 0.25, 1e-12);
    }
}

TEST(BilinearQuad, ShapeFunctionsAtNodes) {
    // At each node, corresponding shape function should be 1, others 0
    const std::array<std::array<Real, 2>, 4> nodes = {{
        {-1.0, -1.0},  // Node 0
        { 1.0, -1.0},  // Node 1
        { 1.0,  1.0},  // Node 2
        {-1.0,  1.0}   // Node 3
    }};

    for (int node = 0; node < 4; ++node) {
        auto N = BilinearQuad::eval(nodes[node][0], nodes[node][1]);
        for (int i = 0; i < 4; ++i) {
            if (i == node) {
                EXPECT_NEAR(N[i], 1.0, 1e-12) << "Node " << node << ", function " << i;
            } else {
                EXPECT_NEAR(N[i], 0.0, 1e-12) << "Node " << node << ", function " << i;
            }
        }
    }
}

TEST(BilinearQuad, PartitionOfUnity) {
    // Sum of shape functions should equal 1 everywhere
    std::vector<std::array<Real, 2>> test_points = {
        {0.0, 0.0},
        {0.5, 0.5},
        {-0.3, 0.7},
        {0.8, -0.4}
    };

    for (const auto& pt : test_points) {
        auto N = BilinearQuad::eval(pt[0], pt[1]);
        Real sum = 0.0;
        for (int i = 0; i < 4; ++i) {
            sum += N[i];
        }
        EXPECT_NEAR(sum, 1.0, 1e-12) << "Point (" << pt[0] << ", " << pt[1] << ")";
    }
}

TEST(BilinearQuad, GradientAtCenter) {
    // Test gradient computation at center
    auto dN = BilinearQuad::grad(0.0, 0.0);

    EXPECT_EQ(dN.rows(), 2);
    EXPECT_EQ(dN.cols(), 4);

    // At center, gradients should be symmetric
    // ∂N/∂ξ at center
    EXPECT_NEAR(dN(0, 0), -0.25, 1e-12);
    EXPECT_NEAR(dN(0, 1),  0.25, 1e-12);
    EXPECT_NEAR(dN(0, 2),  0.25, 1e-12);
    EXPECT_NEAR(dN(0, 3), -0.25, 1e-12);

    // ∂N/∂η at center
    EXPECT_NEAR(dN(1, 0), -0.25, 1e-12);
    EXPECT_NEAR(dN(1, 1), -0.25, 1e-12);
    EXPECT_NEAR(dN(1, 2),  0.25, 1e-12);
    EXPECT_NEAR(dN(1, 3),  0.25, 1e-12);
}

TEST(BilinearQuad, JacobianUnitSquare) {
    // Unit square in physical space: (0,0), (1,0), (1,1), (0,1)
    Eigen::Matrix<Real, 2, 4> nodeCoords;
    nodeCoords << 0.0, 1.0, 1.0, 0.0,
                  0.0, 0.0, 1.0, 1.0;

    Eigen::Matrix<Real, 2, 2> J;
    Real detJ = BilinearQuad::jacobian(0.0, 0.0, nodeCoords, J);

    // For a unit square mapped from [-1,1]², Jacobian should be 0.5*I
    EXPECT_NEAR(J(0, 0), 0.5, 1e-12);
    EXPECT_NEAR(J(0, 1), 0.0, 1e-12);
    EXPECT_NEAR(J(1, 0), 0.0, 1e-12);
    EXPECT_NEAR(J(1, 1), 0.5, 1e-12);

    // Determinant should be 0.25 (area scaling factor)
    EXPECT_NEAR(detJ, 0.25, 1e-12);
}

TEST(BilinearQuad, JacobianRectangle) {
    // Rectangle: (0,0), (2,0), (2,3), (0,3)
    Eigen::Matrix<Real, 2, 4> nodeCoords;
    nodeCoords << 0.0, 2.0, 2.0, 0.0,
                  0.0, 0.0, 3.0, 3.0;

    Eigen::Matrix<Real, 2, 2> J;
    Real detJ = BilinearQuad::jacobian(0.0, 0.0, nodeCoords, J);

    // Expected Jacobian diagonal: [1.0, 1.5]
    EXPECT_NEAR(J(0, 0), 1.0, 1e-12);
    EXPECT_NEAR(J(0, 1), 0.0, 1e-12);
    EXPECT_NEAR(J(1, 0), 0.0, 1e-12);
    EXPECT_NEAR(J(1, 1), 1.5, 1e-12);

    // Determinant = 1.0 * 1.5 = 1.5
    EXPECT_NEAR(detJ, 1.5, 1e-12);
}

TEST(BilinearQuad, JacobianNegativeDeterminantThrows) {
    // Degenerate element with inverted orientation
    Eigen::Matrix<Real, 2, 4> nodeCoords;
    nodeCoords << 0.0, 0.0, 1.0, 1.0,  // Swapped nodes to create negative determinant
                  0.0, 1.0, 1.0, 0.0;

    Eigen::Matrix<Real, 2, 2> J;
    EXPECT_THROW(BilinearQuad::jacobian(0.0, 0.0, nodeCoords, J), std::runtime_error);
}

TEST(BilinearQuad, GradPhysicalUnitSquare) {
    // Unit square: (0,0), (1,0), (1,1), (0,1)
    Eigen::Matrix<Real, 2, 4> nodeCoords;
    nodeCoords << 0.0, 1.0, 1.0, 0.0,
                  0.0, 0.0, 1.0, 1.0;

    auto dN_physical = BilinearQuad::gradPhysical(0.0, 0.0, nodeCoords);

    // For unit square, physical gradients should be 2x the reference gradients
    auto dN_ref = BilinearQuad::grad(0.0, 0.0);

    for (int i = 0; i < 4; ++i) {
        EXPECT_NEAR(dN_physical(0, i), 2.0 * dN_ref(0, i), 1e-12);
        EXPECT_NEAR(dN_physical(1, i), 2.0 * dN_ref(1, i), 1e-12);
    }
}

// ============================================================================
// TrilinearHex Shape Functions Tests
// ============================================================================

TEST(TrilinearHex, ShapeFunctionsAtCenter) {
    // At center (0,0,0), all shape functions should equal 0.125
    auto N = TrilinearHex::eval(0.0, 0.0, 0.0);

    EXPECT_EQ(N.size(), 8);
    for (int i = 0; i < 8; ++i) {
        EXPECT_NEAR(N[i], 0.125, 1e-12);
    }
}

TEST(TrilinearHex, ShapeFunctionsAtNodes) {
    const std::array<std::array<Real, 3>, 8> nodes = {{
        {-1.0, -1.0, -1.0},  // Node 0
        { 1.0, -1.0, -1.0},  // Node 1
        { 1.0,  1.0, -1.0},  // Node 2
        {-1.0,  1.0, -1.0},  // Node 3
        {-1.0, -1.0,  1.0},  // Node 4
        { 1.0, -1.0,  1.0},  // Node 5
        { 1.0,  1.0,  1.0},  // Node 6
        {-1.0,  1.0,  1.0}   // Node 7
    }};

    for (int node = 0; node < 8; ++node) {
        auto N = TrilinearHex::eval(nodes[node][0], nodes[node][1], nodes[node][2]);
        for (int i = 0; i < 8; ++i) {
            if (i == node) {
                EXPECT_NEAR(N[i], 1.0, 1e-12) << "Node " << node << ", function " << i;
            } else {
                EXPECT_NEAR(N[i], 0.0, 1e-12) << "Node " << node << ", function " << i;
            }
        }
    }
}

TEST(TrilinearHex, PartitionOfUnity) {
    std::vector<std::array<Real, 3>> test_points = {
        {0.0, 0.0, 0.0},
        {0.5, 0.5, 0.5},
        {-0.3, 0.7, -0.2}
    };

    for (const auto& pt : test_points) {
        auto N = TrilinearHex::eval(pt[0], pt[1], pt[2]);
        Real sum = 0.0;
        for (int i = 0; i < 8; ++i) {
            sum += N[i];
        }
        EXPECT_NEAR(sum, 1.0, 1e-12);
    }
}

TEST(TrilinearHex, JacobianUnitCube) {
    // Unit cube in physical space
    Eigen::Matrix<Real, 3, 8> nodeCoords;
    nodeCoords << 0.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0, 0.0,
                  0.0, 0.0, 1.0, 1.0, 0.0, 0.0, 1.0, 1.0,
                  0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0;

    Eigen::Matrix<Real, 3, 3> J;
    Real detJ = TrilinearHex::jacobian(0.0, 0.0, 0.0, nodeCoords, J);

    // For unit cube, Jacobian should be 0.5*I
    EXPECT_NEAR(J(0, 0), 0.5, 1e-12);
    EXPECT_NEAR(J(1, 1), 0.5, 1e-12);
    EXPECT_NEAR(J(2, 2), 0.5, 1e-12);

    // Off-diagonal should be zero
    EXPECT_NEAR(J(0, 1), 0.0, 1e-12);
    EXPECT_NEAR(J(0, 2), 0.0, 1e-12);
    EXPECT_NEAR(J(1, 2), 0.0, 1e-12);

    // Determinant should be 0.125 (volume scaling factor)
    EXPECT_NEAR(detJ, 0.125, 1e-12);
}

// ============================================================================
// Quadrature Rules Tests
// ============================================================================

TEST(GaussQuad1D, Order1Correctness) {
    auto qpts = GaussQuad1D::order1();
    EXPECT_EQ(qpts.size(), 1);

    // Point at center
    EXPECT_NEAR(qpts[0].coords[0], 0.0, 1e-12);
    // Weight should integrate constant function to 2 over [-1,1]
    EXPECT_NEAR(qpts[0].weight, 2.0, 1e-12);
}

TEST(GaussQuad1D, Order2Correctness) {
    auto qpts = GaussQuad1D::order2();
    EXPECT_EQ(qpts.size(), 2);

    // Symmetric points
    EXPECT_NEAR(qpts[0].coords[0], -1.0/std::sqrt(3.0), 1e-12);
    EXPECT_NEAR(qpts[1].coords[0],  1.0/std::sqrt(3.0), 1e-12);

    // Equal weights
    EXPECT_NEAR(qpts[0].weight, 1.0, 1e-12);
    EXPECT_NEAR(qpts[1].weight, 1.0, 1e-12);
}

TEST(GaussQuad1D, Order2IntegratesConstant) {
    // ∫₋₁¹ 1 dx = 2
    auto qpts = GaussQuad1D::order2();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        integral += qp.weight * 1.0;  // f(x) = 1
    }
    EXPECT_NEAR(integral, 2.0, 1e-12);
}

TEST(GaussQuad1D, Order2IntegratesLinear) {
    // ∫₋₁¹ x dx = 0
    auto qpts = GaussQuad1D::order2();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        integral += qp.weight * qp.coords[0];  // f(x) = x
    }
    EXPECT_NEAR(integral, 0.0, 1e-12);
}

TEST(GaussQuad1D, Order2IntegratesQuadratic) {
    // ∫₋₁¹ x² dx = 2/3
    auto qpts = GaussQuad1D::order2();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        Real x = qp.coords[0];
        integral += qp.weight * x * x;  // f(x) = x²
    }
    EXPECT_NEAR(integral, 2.0/3.0, 1e-12);
}

TEST(GaussQuad1D, Order3IntegratesCubic) {
    // ∫₋₁¹ x³ dx = 0
    auto qpts = GaussQuad1D::order3();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        Real x = qp.coords[0];
        integral += qp.weight * x * x * x;  // f(x) = x³
    }
    EXPECT_NEAR(integral, 0.0, 1e-12);
}

TEST(GaussQuad2D, Order2x2Correctness) {
    auto qpts = GaussQuad2D::order2x2();
    EXPECT_EQ(qpts.size(), 4);

    Real xi = 1.0 / std::sqrt(3.0);

    // Check points are at correct locations
    EXPECT_NEAR(qpts[0].coords[0], -xi, 1e-12);
    EXPECT_NEAR(qpts[0].coords[1], -xi, 1e-12);
    EXPECT_NEAR(qpts[3].coords[0], -xi, 1e-12);
    EXPECT_NEAR(qpts[3].coords[1],  xi, 1e-12);

    // All weights should be 1.0
    for (const auto& qp : qpts) {
        EXPECT_NEAR(qp.weight, 1.0, 1e-12);
    }
}

TEST(GaussQuad2D, Order2x2IntegratesConstant) {
    // ∫∫ 1 dA = 4 over [-1,1]²
    auto qpts = GaussQuad2D::order2x2();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        integral += qp.weight * 1.0;
    }
    EXPECT_NEAR(integral, 4.0, 1e-12);
}

TEST(GaussQuad2D, Order2x2IntegratesPolynomial) {
    // ∫∫ (x² + y²) dA over [-1,1]²
    // = ∫₋₁¹∫₋₁¹ (x² + y²) dx dy = 2*(2/3) + 2*(2/3) = 8/3
    auto qpts = GaussQuad2D::order2x2();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        Real x = qp.coords[0];
        Real y = qp.coords[1];
        integral += qp.weight * (x*x + y*y);
    }
    EXPECT_NEAR(integral, 8.0/3.0, 1e-11);
}

TEST(GaussQuad3D, Order2x2x2Correctness) {
    auto qpts = GaussQuad3D::order2x2x2();
    EXPECT_EQ(qpts.size(), 8);

    // All weights should be 1.0
    for (const auto& qp : qpts) {
        EXPECT_NEAR(qp.weight, 1.0, 1e-12);
    }
}

TEST(GaussQuad3D, Order2x2x2IntegratesConstant) {
    // ∫∫∫ 1 dV = 8 over [-1,1]³
    auto qpts = GaussQuad3D::order2x2x2();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        integral += qp.weight * 1.0;
    }
    EXPECT_NEAR(integral, 8.0, 1e-12);
}

TEST(GaussQuad3D, Order2x2x2IntegratesPolynomial) {
    // ∫∫∫ (x² + y² + z²) dV over [-1,1]³
    // Each term: ∫₋₁¹ x² dx = 2/3, so ∫∫∫ x² dV = (2/3)*2*2 = 8/3
    // Total = 3 * (8/3) = 8
    auto qpts = GaussQuad3D::order2x2x2();
    Real integral = 0.0;
    for (const auto& qp : qpts) {
        Real x = qp.coords[0];
        Real y = qp.coords[1];
        Real z = qp.coords[2];
        integral += qp.weight * (x*x + y*y + z*z);
    }
    EXPECT_NEAR(integral, 8.0, 1e-11);
}
