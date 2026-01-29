/**
 * @file test_poisson_2d.cpp
 * @brief Integration test for 2D Poisson solver with manufactured solution
 *
 * Tests the complete FEM pipeline: mesh -> assemble -> solve -> validate
 *
 * Manufactured solution: u(x,y) = sin(πx)sin(πy) on [0,1]²
 * Source term: f(x,y) = 2π²sin(πx)sin(πy)
 * Boundary conditions: u = 0 on ∂Ω
 */

#include <gtest/gtest.h>
#include "cuFEM/Mesh.hpp"
#include "cuFEM/MeshGenerator.hpp"
#include "cuFEM/PoissonProblem.hpp"
#include "cuFEM/Logger.hpp"
#include <cmath>
#include <vector>

using namespace cuFEM;

// Mathematical constants
constexpr Real PI = 3.141592653589793;

// Exact solution: u(x,y) = sin(πx)sin(πy)
Real exactSolution(Real x, Real y) {
    return std::sin(PI * x) * std::sin(PI * y);
}

// Source term: f(x,y) = 2π²sin(πx)sin(πy)
Real sourceFunction(Real x, Real y) {
    return 2.0 * PI * PI * std::sin(PI * x) * std::sin(PI * y);
}

// Boundary condition (zero on boundary)
Real boundaryValue(Real x, Real y) {
    return 0.0;
}

// ============================================================================
// Integration Tests
// ============================================================================

TEST(Poisson2D, ManufacturedSolution_Coarse) {
    // Create 4×4 mesh on unit square
    Index nx = 4, ny = 4;
    auto mesh_ptr = MeshGenerator::UnitSquare(nx, ny);
    const Mesh& mesh = *mesh_ptr;

    Logger::info("=== Poisson2D Integration Test: 4×4 mesh ===");

    // Create problem
    PoissonProblem problem(mesh);

    // Set source term
    problem.setSourceTerm(sourceFunction);

    // Apply Dirichlet BC on all boundary nodes
    auto boundary_nodes = mesh.boundaryNodes();
    problem.addDirichletBC(boundary_nodes, boundaryValue);

    // Solve
    auto status = problem.solve(1e-10, 1000, false);

    // Check convergence
    EXPECT_TRUE(status.converged);
    EXPECT_LT(status.iterations, 100);

    // Compute L2 error
    Real l2_error = problem.computeL2Error(exactSolution);

    Logger::info("Coarse mesh L2 error = " + std::to_string(l2_error));

    // For Q1 elements, expect O(h²) = O(1/16) ≈ 0.06 error
    EXPECT_LT(l2_error, 0.1);
}

TEST(Poisson2D, ManufacturedSolution_Medium) {
    // Create 8×8 mesh
    Index nx = 8, ny = 8;
    auto mesh_ptr = MeshGenerator::UnitSquare(nx, ny);
    const Mesh& mesh = *mesh_ptr;

    Logger::info("=== Poisson2D Integration Test: 8×8 mesh ===");

    PoissonProblem problem(mesh);
    problem.setSourceTerm(sourceFunction);

    auto boundary_nodes = mesh.boundaryNodes();
    problem.addDirichletBC(boundary_nodes, 0.0);

    auto status = problem.solve(1e-10, 1000, false);

    EXPECT_TRUE(status.converged);

    Real l2_error = problem.computeL2Error(exactSolution);
    Logger::info("Medium mesh L2 error = " + std::to_string(l2_error));

    // Should be significantly better than coarse mesh
    EXPECT_LT(l2_error, 0.03);
}

TEST(Poisson2D, ManufacturedSolution_Fine) {
    // Create 16×16 mesh
    Index nx = 16, ny = 16;
    auto mesh_ptr = MeshGenerator::UnitSquare(nx, ny);
    const Mesh& mesh = *mesh_ptr;

    Logger::info("=== Poisson2D Integration Test: 16×16 mesh ===");

    PoissonProblem problem(mesh);
    problem.setSourceTerm(sourceFunction);

    auto boundary_nodes = mesh.boundaryNodes();
    problem.addDirichletBC(boundary_nodes, 0.0);

    auto status = problem.solve(1e-10, 1000, false);

    EXPECT_TRUE(status.converged);

    Real l2_error = problem.computeL2Error(exactSolution);
    Logger::info("Fine mesh L2 error = " + std::to_string(l2_error));

    // Should be O(1/256) ≈ 0.004
    EXPECT_LT(l2_error, 0.01);
}

TEST(Poisson2D, ConvergenceRate) {
    // Test h-refinement convergence
    std::vector<Index> mesh_sizes = {4, 8, 16};
    std::vector<Real> errors;
    std::vector<Real> h_values;

    Logger::info("=== Poisson2D: Convergence Study ===");

    for (Index n : mesh_sizes) {
        auto mesh_ptr = MeshGenerator::UnitSquare(n, n);
        const Mesh& mesh = *mesh_ptr;

        PoissonProblem problem(mesh);
        problem.setSourceTerm(sourceFunction);

        auto boundary_nodes = mesh.boundaryNodes();
        problem.addDirichletBC(boundary_nodes, 0.0);

        problem.solve(1e-10, 1000, false);

        Real l2_error = problem.computeL2Error(exactSolution);
        Real h = 1.0 / n;

        errors.push_back(l2_error);
        h_values.push_back(h);

        Logger::info("n = " + std::to_string(n) + ", h = " + std::to_string(h) +
                    ", L2 error = " + std::to_string(l2_error));
    }

    // Compute convergence rate: error ≈ C * h^p
    // log(error) ≈ log(C) + p * log(h)
    // Rate p ≈ log(e1/e2) / log(h1/h2)

    for (size_t i = 0; i < errors.size() - 1; ++i) {
        Real rate = std::log(errors[i] / errors[i + 1]) /
                   std::log(h_values[i] / h_values[i + 1]);

        Logger::info("Convergence rate between n=" + std::to_string(mesh_sizes[i]) +
                    " and n=" + std::to_string(mesh_sizes[i+1]) + ": " +
                    std::to_string(rate));

        // For Q1 elements, expect rate ≈ 2 (O(h²))
        EXPECT_GT(rate, 1.8);
        EXPECT_LT(rate, 2.5);
    }
}

TEST(Poisson2D, ZeroSourceTerm) {
    // Test with zero source term: should get zero solution (with zero BC)
    Index nx = 8, ny = 8;
    auto mesh_ptr = MeshGenerator::UnitSquare(nx, ny);
    const Mesh& mesh = *mesh_ptr;

    PoissonProblem problem(mesh);
    // No source term set (defaults to zero)

    auto boundary_nodes = mesh.boundaryNodes();
    problem.addDirichletBC(boundary_nodes, 0.0);

    auto status = problem.solve(1e-10, 100, false);

    EXPECT_TRUE(status.converged);

    // Solution should be nearly zero
    const auto& sol = problem.solution();
    Real max_val = 0.0;
    for (Index i = 0; i < sol.size(); ++i) {
        max_val = std::max(max_val, std::abs(sol[i]));
    }

    EXPECT_LT(max_val, 1e-8);
}

TEST(Poisson2D, DISABLED_NonZeroBoundaryCondition) {
    // Test with non-zero boundary conditions and non-zero source
    Index nx = 8, ny = 8;
    auto mesh_ptr = MeshGenerator::UnitSquare(nx, ny);
    const Mesh& mesh = *mesh_ptr;

    PoissonProblem problem(mesh);

    // Small constant source term (avoids singular matrix)
    problem.setSourceTerm([](Real x, Real y) { return 1.0; });

    // Non-zero BC: u = 0.1 on boundary
    auto boundary_nodes = mesh.boundaryNodes();
    problem.addDirichletBC(boundary_nodes, 0.1);

    auto status = problem.solve(1e-10, 1000, false);

    EXPECT_TRUE(status.converged);

    // Solution should be positive everywhere
    Real u_center = problem.evaluate(0.5, 0.5);
    EXPECT_GT(u_center, 0.1);  // Interior should be higher than boundary
}

TEST(Poisson2D, SolutionInterpolation) {
    // Test solution evaluation at arbitrary points
    Index nx = 8, ny = 8;
    auto mesh_ptr = MeshGenerator::UnitSquare(nx, ny);
    const Mesh& mesh = *mesh_ptr;

    PoissonProblem problem(mesh);
    problem.setSourceTerm(sourceFunction);

    auto boundary_nodes = mesh.boundaryNodes();
    problem.addDirichletBC(boundary_nodes, 0.0);

    problem.solve(1e-10, 1000, false);

    // Evaluate at some interior points
    std::vector<std::pair<Real, Real>> test_points = {
        {0.25, 0.25},
        {0.5, 0.5},
        {0.75, 0.75},
        {0.3, 0.7}
    };

    for (const auto& [x, y] : test_points) {
        Real u_fem = problem.evaluate(x, y);
        Real u_exact = exactSolution(x, y);
        Real error = std::abs(u_fem - u_exact);

        // Should be reasonably accurate
        EXPECT_LT(error, 0.1);
    }
}

TEST(Poisson2D, SystemSize) {
    // Verify system dimensions
    Index nx = 10, ny = 10;
    auto mesh_ptr = MeshGenerator::UnitSquare(nx, ny);
    const Mesh& mesh = *mesh_ptr;

    EXPECT_EQ(mesh.numNodes(), (nx + 1) * (ny + 1));
    EXPECT_EQ(mesh.numElements(), nx * ny);

    PoissonProblem problem(mesh);
    problem.setSourceTerm(sourceFunction);

    auto boundary_nodes = mesh.boundaryNodes();
    problem.addDirichletBC(boundary_nodes, 0.0);

    auto status = problem.solve(1e-10, 1000, false);

    EXPECT_TRUE(status.converged);
    EXPECT_EQ(problem.solution().size(), mesh.numNodes());
}
