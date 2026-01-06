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
        bool converged;
        int iterations;
        Real residual;
        Real time_seconds;
    };

} // namespace cuFEM