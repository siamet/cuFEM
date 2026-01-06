#pragma once

#include "cuFEM/Types.hpp"
#include <chrono>
#include <string>

#ifdef __CUDACC__
#include <cuda_runtime.h>
#endif

namespace cuFEM {

/**
 * @brief High-resolution timer for CPU and GPU operations
 *
 * Provides timing utilities for benchmarking both CPU and GPU code.
 * Uses std::chrono for CPU timing and CUDA events for GPU timing.
 *
 * @note GPU timing requires CUDA to be available at compile time
 */
class Timer {
public:
    /**
     * @brief Construct a timer for the specified execution space
     *
     * @param space Execution space (CPU or GPU)
     * @param name Optional name for the timer (used in reporting)
     */
    explicit Timer(ExecutionSpace space = ExecutionSpace::CPU,
                   const std::string& name = "Timer");

    /**
     * @brief Destructor - ensures GPU events are cleaned up
     */
    ~Timer();

    // Delete copy constructor and assignment (RAII for CUDA events)
    Timer(const Timer&) = delete;
    Timer& operator=(const Timer&) = delete;

    // Allow move operations
    Timer(Timer&& other) noexcept;
    Timer& operator=(Timer&& other) noexcept;

    /**
     * @brief Start the timer
     *
     * For GPU timing, records a CUDA event. For CPU timing, captures
     * the current time point.
     */
    void start();

    /**
     * @brief Stop the timer
     *
     * For GPU timing, records a CUDA event and synchronizes. For CPU timing,
     * captures the current time point.
     */
    void stop();

    /**
     * @brief Reset the timer without starting it
     */
    void reset();

    /**
     * @brief Get elapsed time in seconds
     *
     * @return Elapsed time between start() and stop() calls in seconds
     * @throws std::runtime_error If timer was not started or stopped
     */
    Real elapsed() const;

    /**
     * @brief Get elapsed time in milliseconds
     *
     * @return Elapsed time in milliseconds
     */
    Real elapsedMilliseconds() const;

    /**
     * @brief Check if timer is currently running
     */
    bool isRunning() const { return running_; }

    /**
     * @brief Get the timer name
     */
    const std::string& name() const { return name_; }

    /**
     * @brief Print elapsed time to stdout
     *
     * @param prefix Optional prefix message
     */
    void print(const std::string& prefix = "") const;

private:
    ExecutionSpace space_;
    std::string name_;
    bool running_;
    bool has_result_;

    // CPU timing
    using Clock = std::chrono::high_resolution_clock;
    using TimePoint = std::chrono::time_point<Clock>;
    TimePoint cpu_start_;
    TimePoint cpu_stop_;

#ifdef __CUDACC__
    // GPU timing
    cudaEvent_t gpu_start_;
    cudaEvent_t gpu_stop_;
#else
    // Placeholder when CUDA is not available
    void* gpu_start_;
    void* gpu_stop_;
#endif

    void cleanup();
};

/**
 * @brief RAII-style scoped timer that automatically starts/stops
 *
 * Useful for timing a scope:
 * @code
 * {
 *     ScopedTimer timer(ExecutionSpace::GPU, "MyOperation");
 *     // ... code to time ...
 * } // Automatically stops and prints elapsed time
 * @endcode
 */
class ScopedTimer {
public:
    ScopedTimer(ExecutionSpace space, const std::string& name)
        : timer_(space, name) {
        timer_.start();
    }

    ~ScopedTimer() {
        timer_.stop();
        timer_.print();
    }

    Timer& timer() { return timer_; }

private:
    Timer timer_;
};

} // namespace cuFEM
