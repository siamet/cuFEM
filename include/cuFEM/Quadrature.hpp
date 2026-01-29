/**
 * @file Quadrature.hpp
 * @brief Gauss-Legendre quadrature rules for numerical integration
 *
 * Provides quadrature points and weights for numerical integration over
 * reference elements using Gauss-Legendre quadrature.
 *
 * Integration formula: ∫f(x)dx ≈ Σᵢ wᵢ·f(xᵢ)
 */

#pragma once

#include "Types.hpp"
#include <array>
#include <stdexcept>
#include <cmath>

namespace cuFEM {

/**
 * @brief Quadrature point with coordinates and weight
 */
template<int Dim>
struct QuadraturePoint {
    std::array<Real, Dim> coords;  ///< Quadrature point coordinates
    Real weight;                    ///< Integration weight

    QuadraturePoint() : coords{}, weight(0.0) {}

    QuadraturePoint(std::array<Real, Dim> c, Real w)
        : coords(c), weight(w) {}
};

/**
 * @brief 1D Gauss-Legendre quadrature rules
 *
 * Provides quadrature points and weights for integration over [-1,1]
 */
class GaussQuad1D {
public:
    /**
     * @brief Get 1-point Gauss quadrature rule (exact for polynomials up to degree 1)
     *
     * Point: ξ = 0, Weight: w = 2
     */
    static std::array<QuadraturePoint<1>, 1> order1() {
        return {{
            {{0.0}, 2.0}
        }};
    }

    /**
     * @brief Get 2-point Gauss quadrature rule (exact for polynomials up to degree 3)
     *
     * Points: ξ = ±1/√3, Weights: w = 1
     */
    static std::array<QuadraturePoint<1>, 2> order2() {
        constexpr Real xi = 0.577350269189626;  // 1/√3
        return {{
            {{-xi}, 1.0},
            {{ xi}, 1.0}
        }};
    }

    /**
     * @brief Get 3-point Gauss quadrature rule (exact for polynomials up to degree 5)
     *
     * Points: ξ = 0, ±√(3/5)
     * Weights: w₀ = 8/9, w₁ = w₂ = 5/9
     */
    static std::array<QuadraturePoint<1>, 3> order3() {
        constexpr Real xi = 0.774596669241483;  // √(3/5)
        constexpr Real w0 = 0.888888888888889;  // 8/9
        constexpr Real w1 = 0.555555555555556;  // 5/9
        return {{
            {{-xi}, w1},
            {{ 0.0}, w0},
            {{ xi}, w1}
        }};
    }

    /**
     * @brief Get 4-point Gauss quadrature rule (exact for polynomials up to degree 7)
     */
    static std::array<QuadraturePoint<1>, 4> order4() {
        constexpr Real xi1 = 0.339981043584856;  // √(3/7 - 2/7·√(6/5))
        constexpr Real xi2 = 0.861136311594053;  // √(3/7 + 2/7·√(6/5))
        constexpr Real w1  = 0.652145154862546;  // (18 + √30)/36
        constexpr Real w2  = 0.347854845137454;  // (18 - √30)/36
        return {{
            {{-xi2}, w2},
            {{-xi1}, w1},
            {{ xi1}, w1},
            {{ xi2}, w2}
        }};
    }
};

/**
 * @brief 2D Gauss-Legendre quadrature rules for quadrilaterals
 *
 * Tensor product of 1D Gauss rules over [-1,1]²
 */
class GaussQuad2D {
public:
    /**
     * @brief 1×1 quadrature (1 point, exact for Q1 elements)
     */
    static std::array<QuadraturePoint<2>, 1> order1x1() {
        return {{
            {{0.0, 0.0}, 4.0}
        }};
    }

    /**
     * @brief 2×2 quadrature (4 points, exact for Q3 elements)
     *
     * Most commonly used for bilinear quadrilaterals
     */
    static std::array<QuadraturePoint<2>, 4> order2x2() {
        constexpr Real xi = 0.577350269189626;  // 1/√3
        constexpr Real w  = 1.0;
        return {{
            {{-xi, -xi}, w * w},
            {{ xi, -xi}, w * w},
            {{ xi,  xi}, w * w},
            {{-xi,  xi}, w * w}
        }};
    }

    /**
     * @brief 3×3 quadrature (9 points, exact for Q5 elements)
     */
    static std::array<QuadraturePoint<2>, 9> order3x3() {
        constexpr Real xi = 0.774596669241483;  // √(3/5)
        constexpr Real w0 = 0.888888888888889;  // 8/9
        constexpr Real w1 = 0.555555555555556;  // 5/9

        return {{
            {{-xi, -xi}, w1 * w1},
            {{ 0.0, -xi}, w0 * w1},
            {{ xi, -xi}, w1 * w1},

            {{-xi,  0.0}, w1 * w0},
            {{ 0.0,  0.0}, w0 * w0},
            {{ xi,  0.0}, w1 * w0},

            {{-xi,  xi}, w1 * w1},
            {{ 0.0,  xi}, w0 * w1},
            {{ xi,  xi}, w1 * w1}
        }};
    }

    /**
     * @brief 4×4 quadrature (16 points, exact for Q7 elements)
     */
    static std::array<QuadraturePoint<2>, 16> order4x4() {
        constexpr Real xi1 = 0.339981043584856;
        constexpr Real xi2 = 0.861136311594053;
        constexpr Real w1  = 0.652145154862546;
        constexpr Real w2  = 0.347854845137454;

        const std::array<Real, 4> pts = {-xi2, -xi1, xi1, xi2};
        const std::array<Real, 4> wts = {w2, w1, w1, w2};

        std::array<QuadraturePoint<2>, 16> qpts;
        int idx = 0;
        for (int j = 0; j < 4; ++j) {
            for (int i = 0; i < 4; ++i) {
                qpts[idx++] = {{pts[i], pts[j]}, wts[i] * wts[j]};
            }
        }
        return qpts;
    }
};

/**
 * @brief 3D Gauss-Legendre quadrature rules for hexahedra
 *
 * Tensor product of 1D Gauss rules over [-1,1]³
 */
class GaussQuad3D {
public:
    /**
     * @brief 1×1×1 quadrature (1 point)
     */
    static std::array<QuadraturePoint<3>, 1> order1x1x1() {
        return {{
            {{0.0, 0.0, 0.0}, 8.0}
        }};
    }

    /**
     * @brief 2×2×2 quadrature (8 points, most common for trilinear hexes)
     */
    static std::array<QuadraturePoint<3>, 8> order2x2x2() {
        constexpr Real xi = 0.577350269189626;  // 1/√3
        constexpr Real w  = 1.0;
        return {{
            {{-xi, -xi, -xi}, w * w * w},
            {{ xi, -xi, -xi}, w * w * w},
            {{ xi,  xi, -xi}, w * w * w},
            {{-xi,  xi, -xi}, w * w * w},
            {{-xi, -xi,  xi}, w * w * w},
            {{ xi, -xi,  xi}, w * w * w},
            {{ xi,  xi,  xi}, w * w * w},
            {{-xi,  xi,  xi}, w * w * w}
        }};
    }

    /**
     * @brief 3×3×3 quadrature (27 points)
     */
    static std::array<QuadraturePoint<3>, 27> order3x3x3() {
        constexpr Real xi = 0.774596669241483;  // √(3/5)
        constexpr Real w0 = 0.888888888888889;  // 8/9
        constexpr Real w1 = 0.555555555555556;  // 5/9

        const std::array<Real, 3> pts = {-xi, 0.0, xi};
        const std::array<Real, 3> wts = {w1, w0, w1};

        std::array<QuadraturePoint<3>, 27> qpts;
        int idx = 0;
        for (int k = 0; k < 3; ++k) {
            for (int j = 0; j < 3; ++j) {
                for (int i = 0; i < 3; ++i) {
                    qpts[idx++] = {{pts[i], pts[j], pts[k]},
                                   wts[i] * wts[j] * wts[k]};
                }
            }
        }
        return qpts;
    }
};

/**
 * @brief Helper class to select appropriate quadrature rule
 */
class QuadratureFactory {
public:
    /**
     * @brief Get 2D quadrature rule by order
     *
     * @param order Number of points per dimension (1-4)
     * @return Quadrature points and weights
     * @throws std::invalid_argument if order is not supported
     */
    template<int N>
    static auto get2DQuadrature(int order) {
        switch(order) {
            case 1:
                if constexpr (N == 1) return GaussQuad2D::order1x1();
                throw std::invalid_argument("Order 1 has 1 point, not " + std::to_string(N));
            case 2:
                if constexpr (N == 4) return GaussQuad2D::order2x2();
                throw std::invalid_argument("Order 2 has 4 points, not " + std::to_string(N));
            case 3:
                if constexpr (N == 9) return GaussQuad2D::order3x3();
                throw std::invalid_argument("Order 3 has 9 points, not " + std::to_string(N));
            case 4:
                if constexpr (N == 16) return GaussQuad2D::order4x4();
                throw std::invalid_argument("Order 4 has 16 points, not " + std::to_string(N));
            default:
                throw std::invalid_argument("Unsupported quadrature order: " + std::to_string(order));
        }
    }

    /**
     * @brief Get 3D quadrature rule by order
     *
     * @param order Number of points per dimension (1-3)
     * @return Quadrature points and weights
     * @throws std::invalid_argument if order is not supported
     */
    template<int N>
    static auto get3DQuadrature(int order) {
        switch(order) {
            case 1:
                if constexpr (N == 1) return GaussQuad3D::order1x1x1();
                throw std::invalid_argument("Order 1 has 1 point, not " + std::to_string(N));
            case 2:
                if constexpr (N == 8) return GaussQuad3D::order2x2x2();
                throw std::invalid_argument("Order 2 has 8 points, not " + std::to_string(N));
            case 3:
                if constexpr (N == 27) return GaussQuad3D::order3x3x3();
                throw std::invalid_argument("Order 3 has 27 points, not " + std::to_string(N));
            default:
                throw std::invalid_argument("Unsupported quadrature order: " + std::to_string(order));
        }
    }
};

} // namespace cuFEM
