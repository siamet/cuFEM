/**
 * @file test_cg.cpp
 * @brief Unit tests for Conjugate Gradient solver
 */

#include <gtest/gtest.h>
#include "cuFEM/ConjugateGradient.hpp"
#include "cuFEM/Vector.hpp"
#include "cuFEM/SparseMatrix.hpp"
#include <cmath>

using namespace cuFEM;

// ============================================================================
// Helper Functions
// ============================================================================

/**
 * @brief Create a simple 1D Laplacian matrix (tridiagonal)
 *
 * Creates matrix:
 * [ 2 -1  0  0  ...]
 * [-1  2 -1  0  ...]
 * [ 0 -1  2 -1  ...]
 * [...]
 *
 * This matrix is SPD and commonly arises in FEM
 */
SparseMatrix create1DLaplacian(Index n) {
    std::vector<Index> row_ptr;
    std::vector<Index> col_indices;
    std::vector<Real> values;

    row_ptr.push_back(0);

    for (Index i = 0; i < n; ++i) {
        // Off-diagonal left
        if (i > 0) {
            col_indices.push_back(i - 1);
            values.push_back(-1.0);
        }

        // Diagonal
        col_indices.push_back(i);
        values.push_back(2.0);

        // Off-diagonal right
        if (i < n - 1) {
            col_indices.push_back(i + 1);
            values.push_back(-1.0);
        }

        row_ptr.push_back(col_indices.size());
    }

    return SparseMatrix(n, n,
                       std::move(row_ptr),
                       std::move(col_indices),
                       std::move(values));
}

// ============================================================================
// ConjugateGradient Tests
// ============================================================================

TEST(ConjugateGradient, IdentityMatrix) {
    // Solve I*x = b, where I is identity
    // Solution should be x = b
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 1.0, 1.0};

    SparseMatrix I(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    Vector b({1.0, 2.0, 3.0});
    Vector x(3, 0.0);

    ConjugateGradient cg(100, 1e-10, false);
    SolverStatus status = cg.solve(I, b, x);

    EXPECT_TRUE(status.converged);
    EXPECT_LE(status.iterations, 1);  // Should converge in 1 iteration

    // Check solution
    EXPECT_NEAR(x[0], 1.0, 1e-9);
    EXPECT_NEAR(x[1], 2.0, 1e-9);
    EXPECT_NEAR(x[2], 3.0, 1e-9);
}

TEST(ConjugateGradient, DiagonalMatrix) {
    // Diagonal matrix: D = diag(1, 2, 3)
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0};

    SparseMatrix D(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    Vector b({2.0, 4.0, 6.0});
    Vector x(3, 0.0);

    ConjugateGradient cg(100, 1e-10, false);
    SolverStatus status = cg.solve(D, b, x);

    EXPECT_TRUE(status.converged);

    // Solution: x = D^{-1} b = [2, 2, 2]
    EXPECT_NEAR(x[0], 2.0, 1e-9);
    EXPECT_NEAR(x[1], 2.0, 1e-9);
    EXPECT_NEAR(x[2], 2.0, 1e-9);
}

TEST(ConjugateGradient, Laplacian1D_Small) {
    // Small 1D Laplacian: 5x5
    Index n = 5;
    SparseMatrix A = create1DLaplacian(n);

    // Right-hand side (simple case)
    Vector b(n, 1.0);
    Vector x(n, 0.0);

    ConjugateGradient cg(100, 1e-10, false);
    SolverStatus status = cg.solve(A, b, x);

    EXPECT_TRUE(status.converged);
    EXPECT_LT(status.iterations, 50);

    // Verify solution: A*x should equal b
    Vector Ax = A.multiply(x);
    for (Index i = 0; i < n; ++i) {
        EXPECT_NEAR(Ax[i], b[i], 1e-8);
    }
}

TEST(ConjugateGradient, Laplacian1D_Medium) {
    // Medium-sized problem
    Index n = 50;
    SparseMatrix A = create1DLaplacian(n);

    Vector b(n, 1.0);
    Vector x(n, 0.0);

    ConjugateGradient cg(200, 1e-9, false);
    SolverStatus status = cg.solve(A, b, x);

    EXPECT_TRUE(status.converged);

    // Verify residual
    Vector Ax = A.multiply(x);
    Vector residual = b - Ax;
    Real residual_norm = residual.norm();
    Real b_norm = b.norm();

    EXPECT_LT(residual_norm / b_norm, 1e-8);
}

TEST(ConjugateGradient, ZeroRHS) {
    // When b = 0, solution should be x = 0
    Index n = 10;
    SparseMatrix A = create1DLaplacian(n);

    Vector b(n, 0.0);
    Vector x(n, 1.0);  // Non-zero initial guess

    ConjugateGradient cg(100, 1e-10, false);
    SolverStatus status = cg.solve(A, b, x);

    EXPECT_TRUE(status.converged);

    // Solution should be zero (or very close)
    for (Index i = 0; i < n; ++i) {
        EXPECT_NEAR(x[i], 0.0, 1e-9);
    }
}

TEST(ConjugateGradient, NonZeroInitialGuess) {
    // Test with non-zero initial guess
    Index n = 10;
    SparseMatrix A = create1DLaplacian(n);

    Vector b(n, 1.0);
    Vector x(n, 0.5);  // Initial guess x = 0.5

    ConjugateGradient cg(100, 1e-10, false);
    SolverStatus status = cg.solve(A, b, x);

    EXPECT_TRUE(status.converged);

    // Verify solution
    Vector Ax = A.multiply(x);
    Vector residual = b - Ax;
    EXPECT_LT(residual.norm() / b.norm(), 1e-8);
}

TEST(ConjugateGradient, ConvergenceMonitoring) {
    Index n = 20;
    SparseMatrix A = create1DLaplacian(n);
    Vector b(n, 1.0);
    Vector x(n, 0.0);

    ConjugateGradient cg(100, 1e-10, false);
    SolverStatus status = cg.solve(A, b, x);

    // Check status fields are populated
    EXPECT_TRUE(status.converged);
    EXPECT_GT(status.iterations, 0);
    EXPECT_GT(status.initial_residual, 0.0);
    EXPECT_GT(status.final_residual, 0.0);
    EXPECT_LT(status.final_residual, status.initial_residual);
    EXPECT_LT(status.relative_error, 1e-9);
}

TEST(ConjugateGradient, MaxIterExceeded) {
    Index n = 50;
    SparseMatrix A = create1DLaplacian(n);
    Vector b(n, 1.0);
    Vector x(n, 0.0);

    // Set very few iterations
    ConjugateGradient cg(5, 1e-10, false);
    SolverStatus status = cg.solve(A, b, x);

    // Should not converge
    EXPECT_FALSE(status.converged);
    EXPECT_EQ(status.iterations, 5);
}

TEST(ConjugateGradient, ToleranceSettings) {
    Index n = 20;
    SparseMatrix A = create1DLaplacian(n);
    Vector b(n, 1.0);

    // Tight tolerance
    {
        Vector x(n, 0.0);
        ConjugateGradient cg(100, 1e-12, false);
        SolverStatus status = cg.solve(A, b, x);
        EXPECT_TRUE(status.converged);
        EXPECT_LT(status.relative_error, 1e-11);
    }

    // Loose tolerance
    {
        Vector x(n, 0.0);
        ConjugateGradient cg(100, 1e-3, false);
        SolverStatus status = cg.solve(A, b, x);
        EXPECT_TRUE(status.converged);
        EXPECT_LT(status.relative_error, 1e-2);
        // Should converge faster
        EXPECT_LE(status.iterations, 10);
    }
}

TEST(ConjugateGradient, SymmetricMatrix) {
    // Create a simple 3x3 SPD matrix
    // A = [ 4  1  0]
    //     [ 1  4  1]
    //     [ 0  1  4]
    std::vector<Index> row_ptr = {0, 2, 5, 7};
    std::vector<Index> col_indices = {0, 1,  0, 1, 2,  1, 2};
    std::vector<Real> values = {4.0, 1.0,  1.0, 4.0, 1.0,  1.0, 4.0};

    SparseMatrix A(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    Vector b({1.0, 2.0, 3.0});
    Vector x(3, 0.0);

    ConjugateGradient cg(100, 1e-10, false);
    SolverStatus status = cg.solve(A, b, x);

    EXPECT_TRUE(status.converged);

    // Verify solution
    Vector Ax = A.multiply(x);
    for (Index i = 0; i < 3; ++i) {
        EXPECT_NEAR(Ax[i], b[i], 1e-9);
    }
}

// ============================================================================
// PreconditionedCG Tests
// ============================================================================

TEST(PreconditionedCG, JacobiPreconditioner) {
    Index n = 20;
    SparseMatrix A = create1DLaplacian(n);
    Vector b(n, 1.0);
    Vector x(n, 0.0);

    PreconditionedCG pcg(100, 1e-10, false);
    SolverStatus status = pcg.solveJacobi(A, b, x);

    EXPECT_TRUE(status.converged);

    // Verify solution
    Vector Ax = A.multiply(x);
    Vector residual = b - Ax;
    EXPECT_LT(residual.norm() / b.norm(), 1e-8);
}

TEST(PreconditionedCG, ConvergesFasterThanCG) {
    Index n = 50;
    SparseMatrix A = create1DLaplacian(n);
    Vector b(n, 1.0);

    // Standard CG
    Vector x_cg(n, 0.0);
    ConjugateGradient cg(200, 1e-9, false);
    SolverStatus status_cg = cg.solve(A, b, x_cg);

    // Preconditioned CG
    Vector x_pcg(n, 0.0);
    PreconditionedCG pcg(200, 1e-9, false);
    SolverStatus status_pcg = pcg.solveJacobi(A, b, x_pcg);

    EXPECT_TRUE(status_cg.converged);
    EXPECT_TRUE(status_pcg.converged);

    // PCG should converge in fewer or equal iterations
    EXPECT_LE(status_pcg.iterations, status_cg.iterations);
}

TEST(PreconditionedCG, LargeSystem) {
    Index n = 100;
    SparseMatrix A = create1DLaplacian(n);
    Vector b(n, 1.0);
    Vector x(n, 0.0);

    PreconditionedCG pcg(300, 1e-8, false);
    SolverStatus status = pcg.solveJacobi(A, b, x);

    EXPECT_TRUE(status.converged);

    // Verify solution quality
    Vector Ax = A.multiply(x);
    Vector residual = b - Ax;
    EXPECT_LT(residual.norm() / b.norm(), 1e-7);
}
