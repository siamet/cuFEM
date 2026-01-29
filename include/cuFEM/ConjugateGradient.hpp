/**
 * @file ConjugateGradient.hpp
 * @brief Conjugate Gradient (CG) iterative solver for SPD systems
 *
 * The CG method solves Ax = b for symmetric positive definite matrices A.
 * It is the solver of choice for FEM systems arising from elliptic PDEs.
 *
 * Algorithm:
 *   r = b - A*x
 *   p = r
 *   for k = 0 to max_iter:
 *     α = (r·r) / (p·A*p)
 *     x = x + α*p
 *     r_new = r - α*A*p
 *     β = (r_new·r_new) / (r·r)
 *     p = r_new + β*p
 *     r = r_new
 */

#pragma once

#include "Types.hpp"
#include "Vector.hpp"
#include "SparseMatrix.hpp"
#include "Logger.hpp"
#include <cmath>
#include <stdexcept>

namespace cuFEM {

/**
 * @brief Conjugate Gradient solver for SPD systems
 */
class ConjugateGradient {
public:
    /**
     * @brief Constructor with solver parameters
     *
     * @param max_iter Maximum number of iterations
     * @param tolerance Relative residual tolerance for convergence
     * @param verbose Print convergence information
     */
    ConjugateGradient(Index max_iter = 1000,
                     Real tolerance = 1e-6,
                     bool verbose = false)
        : max_iter_(max_iter),
          tolerance_(tolerance),
          verbose_(verbose) {}

    /**
     * @brief Solve the linear system Ax = b
     *
     * @param A Coefficient matrix (SPD)
     * @param b Right-hand side vector
     * @param x Solution vector (input: initial guess, output: solution)
     * @return Solver status with convergence information
     * @throws std::invalid_argument if dimensions don't match
     */
    SolverStatus solve(const SparseMatrix& A,
                      const Vector& b,
                      Vector& x) {
        // Validate dimensions
        if (A.numRows() != A.numCols()) {
            throw std::invalid_argument("CG requires square matrix");
        }
        if (A.numRows() != b.size() || A.numRows() != x.size()) {
            throw std::invalid_argument("CG: Matrix-vector dimension mismatch");
        }

        SolverStatus status;
        const Index n = b.size();

        // Initialize vectors
        Vector r(n);      // residual: r = b - A*x
        Vector p(n);      // search direction
        Vector Ap(n);     // A*p

        // Compute initial residual: r = b - A*x
        Vector Ax = A.multiply(x);
        for (Index i = 0; i < n; ++i) {
            r[i] = b[i] - Ax[i];
        }

        Real r_dot_r = r.dot(r);
        status.initial_residual = std::sqrt(r_dot_r);

        // Check for trivial solution
        if (status.initial_residual < tolerance_) {
            status.converged = true;
            status.iterations = 0;
            status.final_residual = status.initial_residual;
            status.relative_error = 0.0;
            return status;
        }

        // Initialize search direction: p = r
        p.copy(r);

        if (verbose_) {
            Logger::info("CG: Initial residual = " + std::to_string(status.initial_residual));
        }

        // CG iterations
        for (Index iter = 0; iter < max_iter_; ++iter) {
            // Compute Ap = A * p
            Ap = A.multiply(p);

            // Compute step size: α = (r·r) / (p·A*p)
            Real p_dot_Ap = p.dot(Ap);

            if (std::abs(p_dot_Ap) < 1e-15) {
                Logger::warn("CG: p·Ap = 0, matrix may not be positive definite");
                status.converged = false;
                return status;
            }

            Real alpha = r_dot_r / p_dot_Ap;

            // Update solution: x = x + α*p
            x.axpy(alpha, p);

            // Update residual: r = r - α*A*p
            r.axpy(-alpha, Ap);

            // Compute new residual norm
            Real r_dot_r_new = r.dot(r);
            Real residual_norm = std::sqrt(r_dot_r_new);
            Real relative_residual = residual_norm / status.initial_residual;

            status.iterations = iter + 1;
            status.final_residual = residual_norm;
            status.relative_error = relative_residual;

            // Check convergence
            if (relative_residual < tolerance_) {
                status.converged = true;

                if (verbose_) {
                    Logger::info("CG: Converged in " + std::to_string(iter + 1) + " iterations");
                    Logger::info("CG: Final residual = " + std::to_string(residual_norm) +
                               " (relative = " + std::to_string(relative_residual) + ")");
                }
                return status;
            }

            if (verbose_ && (iter + 1) % 10 == 0) {
                Logger::info("CG: Iteration " + std::to_string(iter + 1) +
                           ", residual = " + std::to_string(residual_norm) +
                           " (relative = " + std::to_string(relative_residual) + ")");
            }

            // Update search direction: p = r + β*p
            // β = (r_new·r_new) / (r_old·r_old)
            Real beta = r_dot_r_new / r_dot_r;

            // p = r + β*p
            for (Index i = 0; i < n; ++i) {
                p[i] = r[i] + beta * p[i];
            }

            r_dot_r = r_dot_r_new;
        }

        // Did not converge
        status.converged = false;

        if (verbose_) {
            Logger::warn("CG: Did not converge in " + std::to_string(max_iter_) + " iterations");
            Logger::warn("CG: Final residual = " + std::to_string(status.final_residual) +
                       " (relative = " + std::to_string(status.relative_error) + ")");
        }

        return status;
    }

    /**
     * @brief Solve with zero initial guess
     */
    SolverStatus solve(const SparseMatrix& A, const Vector& b) {
        Vector x(b.size(), 0.0);
        return solve(A, b, x);
    }

    // ========================================================================
    // Parameter Accessors
    // ========================================================================

    void setMaxIter(Index max_iter) { max_iter_ = max_iter; }
    void setTolerance(Real tolerance) { tolerance_ = tolerance; }
    void setVerbose(bool verbose) { verbose_ = verbose; }

    Index maxIter() const { return max_iter_; }
    Real tolerance() const { return tolerance_; }
    bool verbose() const { return verbose_; }

private:
    Index max_iter_;     ///< Maximum number of iterations
    Real tolerance_;     ///< Convergence tolerance
    bool verbose_;       ///< Print convergence info
};

/**
 * @brief Preconditioned Conjugate Gradient (PCG) solver
 *
 * Solves Ax = b with preconditioner M using the PCG algorithm.
 * Currently implements Jacobi (diagonal) preconditioner.
 */
class PreconditionedCG {
public:
    /**
     * @brief Constructor
     */
    PreconditionedCG(Index max_iter = 1000,
                    Real tolerance = 1e-6,
                    bool verbose = false)
        : max_iter_(max_iter),
          tolerance_(tolerance),
          verbose_(verbose) {}

    /**
     * @brief Solve with Jacobi (diagonal) preconditioner
     *
     * M = diag(A), so M^{-1} z = r means z_i = r_i / A_ii
     */
    SolverStatus solveJacobi(const SparseMatrix& A,
                            const Vector& b,
                            Vector& x) {
        // Extract diagonal for preconditioner
        Vector diag_inv = extractDiagonalInverse(A);

        return solvePreconditioned(A, b, x, diag_inv);
    }

private:
    /**
     * @brief Extract inverse diagonal of matrix
     */
    Vector extractDiagonalInverse(const SparseMatrix& A) {
        Index n = A.numRows();
        Vector diag_inv(n, 1.0);  // Default to 1.0 if diagonal is zero

        for (Index i = 0; i < n; ++i) {
            Real diag_value = A(i, i);
            if (std::abs(diag_value) > 1e-15) {
                diag_inv[i] = 1.0 / diag_value;
            } else {
                Logger::warn("PCG: Zero diagonal at row " + std::to_string(i));
            }
        }

        return diag_inv;
    }

    /**
     * @brief PCG algorithm with given preconditioner
     */
    SolverStatus solvePreconditioned(const SparseMatrix& A,
                                    const Vector& b,
                                    Vector& x,
                                    const Vector& M_inv) {
        SolverStatus status;
        const Index n = b.size();

        Vector r(n);      // residual
        Vector z(n);      // preconditioned residual
        Vector p(n);      // search direction
        Vector Ap(n);     // A*p

        // r = b - A*x
        Vector Ax = A.multiply(x);
        for (Index i = 0; i < n; ++i) {
            r[i] = b[i] - Ax[i];
        }

        status.initial_residual = r.norm();

        if (status.initial_residual < tolerance_) {
            status.converged = true;
            status.iterations = 0;
            status.final_residual = status.initial_residual;
            return status;
        }

        // z = M^{-1} * r
        for (Index i = 0; i < n; ++i) {
            z[i] = M_inv[i] * r[i];
        }

        p.copy(z);
        Real r_dot_z = r.dot(z);

        if (verbose_) {
            Logger::info("PCG: Initial residual = " + std::to_string(status.initial_residual));
        }

        for (Index iter = 0; iter < max_iter_; ++iter) {
            Ap = A.multiply(p);

            Real p_dot_Ap = p.dot(Ap);
            if (std::abs(p_dot_Ap) < 1e-15) {
                Logger::warn("PCG: p·Ap = 0");
                status.converged = false;
                return status;
            }

            Real alpha = r_dot_z / p_dot_Ap;

            x.axpy(alpha, p);
            r.axpy(-alpha, Ap);

            Real residual_norm = r.norm();
            Real relative_residual = residual_norm / status.initial_residual;

            status.iterations = iter + 1;
            status.final_residual = residual_norm;
            status.relative_error = relative_residual;

            if (relative_residual < tolerance_) {
                status.converged = true;
                if (verbose_) {
                    Logger::info("PCG: Converged in " + std::to_string(iter + 1) + " iterations");
                }
                return status;
            }

            // z = M^{-1} * r
            for (Index i = 0; i < n; ++i) {
                z[i] = M_inv[i] * r[i];
            }

            Real r_dot_z_new = r.dot(z);
            Real beta = r_dot_z_new / r_dot_z;

            for (Index i = 0; i < n; ++i) {
                p[i] = z[i] + beta * p[i];
            }

            r_dot_z = r_dot_z_new;

            if (verbose_ && (iter + 1) % 10 == 0) {
                Logger::info("PCG: Iteration " + std::to_string(iter + 1) +
                           ", residual = " + std::to_string(residual_norm));
            }
        }

        status.converged = false;
        if (verbose_) {
            Logger::warn("PCG: Did not converge in " + std::to_string(max_iter_) + " iterations");
        }

        return status;
    }

    Index max_iter_;
    Real tolerance_;
    bool verbose_;
};

} // namespace cuFEM
