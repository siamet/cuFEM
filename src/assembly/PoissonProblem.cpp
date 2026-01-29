/**
 * @file PoissonProblem.cpp
 * @brief Implementation of Poisson problem solver
 */

#include "cuFEM/PoissonProblem.hpp"
#include "cuFEM/ShapeFunctions.hpp"
#include "cuFEM/Quadrature.hpp"
#include <cmath>

namespace cuFEM {

Real PoissonProblem::evaluate(Real x, Real y) const {
    if (!solved_) {
        throw std::runtime_error("Problem not yet solved");
    }

    // Find element containing (x, y) - simple linear search for now
    const Index n_elems = mesh_.numElements();

    for (Index e = 0; e < n_elems; ++e) {
        const auto& elem = mesh_.elements().row(e);

        // Get element bounds
        Real x_min = mesh_.nodes()(elem[0], 0);
        Real x_max = mesh_.nodes()(elem[1], 0);
        Real y_min = mesh_.nodes()(elem[0], 1);
        Real y_max = mesh_.nodes()(elem[3], 1);

        // Check if point is in element (axis-aligned quad)
        if (x >= x_min && x <= x_max && y >= y_min && y <= y_max) {
            // Map to reference element [-1, 1]²
            Real xi = 2.0 * (x - x_min) / (x_max - x_min) - 1.0;
            Real eta = 2.0 * (y - y_min) / (y_max - y_min) - 1.0;

            // Interpolate using shape functions
            auto N = BilinearQuad::eval(xi, eta);

            Real u = 0.0;
            for (int i = 0; i < 4; ++i) {
                u += N[i] * solution_[elem[i]];
            }

            return u;
        }
    }

    throw std::runtime_error("Point (" + std::to_string(x) + ", " +
                            std::to_string(y) + ") not found in mesh");
}

Real PoissonProblem::computeL2Error(
    std::function<Real(Real, Real)> exact_solution) const {

    if (!solved_) {
        throw std::runtime_error("Problem not yet solved");
    }

    Real error_squared = 0.0;
    const Index n_elems = mesh_.numElements();

    // Integrate error over each element
    for (Index e = 0; e < n_elems; ++e) {
        const auto& elem = mesh_.elements().row(e);

        // Get element node coordinates
        Eigen::Matrix<Real, 2, 4> node_coords;
        for (int i = 0; i < 4; ++i) {
            node_coords(0, i) = mesh_.nodes()(elem[i], 0);  // x
            node_coords(1, i) = mesh_.nodes()(elem[i], 1);  // y
        }

        // Get nodal solution values
        std::array<Real, 4> u_nodal;
        for (int i = 0; i < 4; ++i) {
            u_nodal[i] = solution_[elem[i]];
        }

        // Integrate using 3×3 Gauss quadrature for accuracy
        auto qpts = GaussQuad2D::order3x3();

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

            // Interpolate FEM solution
            Real u_h = 0.0;
            for (int i = 0; i < 4; ++i) {
                u_h += N[i] * u_nodal[i];
            }

            // Evaluate exact solution
            Real u_exact = exact_solution(x, y);

            // Compute Jacobian determinant
            Eigen::Matrix<Real, 2, 2> J;
            Real detJ = BilinearQuad::jacobian(xi, eta, node_coords, J);

            // Add to integral
            Real diff = u_h - u_exact;
            error_squared += diff * diff * detJ * w;
        }
    }

    return std::sqrt(error_squared);
}

} // namespace cuFEM
