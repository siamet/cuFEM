/**
 * @file PoissonProblem.hpp
 * @brief High-level interface for solving 2D Poisson equation
 *
 * Solves: -∇²u = f in Ω
 *         u = g on ∂Ω (Dirichlet BC)
 */

#pragma once

#include "Types.hpp"
#include "Mesh.hpp"
#include "Assembler.hpp"
#include "ConjugateGradient.hpp"
#include "Vector.hpp"
#include <functional>

namespace cuFEM {

/**
 * @brief Poisson problem solver
 *
 * Complete solver for 2D Poisson equation:
 * 1. Mesh setup
 * 2. System assembly
 * 3. Iterative solve
 * 4. Solution retrieval
 */
class PoissonProblem {
public:
    /**
     * @brief Constructor
     *
     * @param mesh FEM mesh
     */
    explicit PoissonProblem(const Mesh& mesh)
        : mesh_(mesh),
          assembler_(mesh),
          solution_(mesh.numNodes(), 0.0),
          solved_(false) {}

    /**
     * @brief Set source term f(x,y)
     */
    void setSourceTerm(std::function<Real(Real, Real)> f) {
        source_function_ = f;
    }

    /**
     * @brief Add Dirichlet boundary condition
     *
     * @param nodes Node indices where BC applies
     * @param values BC values at each node
     */
    void addDirichletBC(std::vector<Index> nodes, std::vector<Real> values) {
        bcs_.emplace_back(BCType::Dirichlet, std::move(nodes), std::move(values));
    }

    /**
     * @brief Add Dirichlet BC with constant value
     */
    void addDirichletBC(std::vector<Index> nodes, Real value) {
        std::vector<Real> values(nodes.size(), value);
        addDirichletBC(std::move(nodes), std::move(values));
    }

    /**
     * @brief Add Dirichlet BC from function g(x,y)
     */
    void addDirichletBC(const std::vector<Index>& nodes,
                       std::function<Real(Real, Real)> bc_function) {
        std::vector<Real> values;
        values.reserve(nodes.size());

        for (Index node : nodes) {
            Real x = mesh_.nodes()(node, 0);
            Real y = mesh_.nodes()(node, 1);
            values.push_back(bc_function(x, y));
        }

        addDirichletBC(std::vector<Index>(nodes), std::move(values));
    }

    /**
     * @brief Solve the Poisson equation
     *
     * @param tolerance CG solver tolerance
     * @param max_iter Maximum CG iterations
     * @param verbose Print solver progress
     * @return Solver status
     */
    SolverStatus solve(Real tolerance = 1e-9,
                      Index max_iter = 1000,
                      bool verbose = false) {

        Logger::info("PoissonProblem: Starting solve");

        // Assemble system
        SparseMatrix K;
        Vector F;

        if (source_function_) {
            assembler_.assemble(source_function_, bcs_, K, F);
        } else {
            // Zero source term
            auto zero_source = [](Real x, Real y) { return 0.0; };
            assembler_.assemble(zero_source, bcs_, K, F);
        }

        Logger::info("PoissonProblem: System size = " +
                    std::to_string(K.numRows()) + " DOFs, " +
                    std::to_string(K.nnz()) + " non-zeros");

        // Solve with CG
        ConjugateGradient cg(max_iter, tolerance, verbose);
        auto status = cg.solve(K, F, solution_);

        if (status.converged) {
            Logger::info("PoissonProblem: Converged in " +
                        std::to_string(status.iterations) + " iterations");
        } else {
            Logger::warn("PoissonProblem: Did not converge");
        }

        solved_ = status.converged;
        return status;
    }

    /**
     * @brief Get solution vector
     */
    const Vector& solution() const {
        if (!solved_) {
            throw std::runtime_error("Problem not yet solved");
        }
        return solution_;
    }

    /**
     * @brief Evaluate solution at a point (x, y)
     *
     * Uses bilinear interpolation within the element containing (x,y)
     */
    Real evaluate(Real x, Real y) const;

    /**
     * @brief Compute L2 error against analytical solution
     *
     * L2 error = sqrt(∫ (u_h - u_exact)² dΩ)
     */
    Real computeL2Error(std::function<Real(Real, Real)> exact_solution) const;

    /**
     * @brief Get mesh
     */
    const Mesh& mesh() const { return mesh_; }

    /**
     * @brief Check if problem is solved
     */
    bool isSolved() const { return solved_; }

private:
    const Mesh& mesh_;
    CPUAssembler assembler_;
    Vector solution_;
    bool solved_;

    std::function<Real(Real, Real)> source_function_;
    std::vector<BoundaryCondition> bcs_;
};

} // namespace cuFEM
