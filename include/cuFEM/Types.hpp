#pragma once
#include <vector>
#include <memory>
#include <cstdint>

namespace cuFEM {
    //Precision control
    using Real = double;
    using Index = std::int32_t;


    //Memory ownership
    template<typename T>
    using UniquePtr = std::unique_ptr<T>;

    template<typename T>
    using SharedPtr = std::shared_ptr<T>;

    //Execution policies
    enum class ExecutionSpace {
        CPU,
        GPU
    };

    //Solver status
    struct SolverStatus {
        bool converged;          ///< Did the solver converge?
        Index iterations;        ///< Number of iterations performed
        Real initial_residual;   ///< Initial residual norm
        Real final_residual;     ///< Final residual norm
        Real relative_error;     ///< Final relative residual
        Real time_seconds;       ///< Solve time in seconds

        SolverStatus()
            : converged(false), iterations(0),
              initial_residual(0.0), final_residual(0.0),
              relative_error(0.0), time_seconds(0.0) {}
    };

} // namespace cuFEM