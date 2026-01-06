#include "cuFEM/Timer.hpp"
#include <iostream>
#include <iomanip>
#include <stdexcept>

#ifdef __CUDACC__
#include <cuda_runtime.h>
#endif

namespace cuFEM {

Timer::Timer(ExecutionSpace space, const std::string& name)
    : space_(space),
      name_(name),
      running_(false),
      has_result_(false),
      gpu_start_(nullptr),
      gpu_stop_(nullptr) {

#ifdef __CUDACC__
    if (space_ == ExecutionSpace::GPU) {
        cudaEventCreate(&gpu_start_);
        cudaEventCreate(&gpu_stop_);
    }
#else
    if (space_ == ExecutionSpace::GPU) {
        throw std::runtime_error(
            "GPU timing requested but CUDA is not available");
    }
#endif
}

Timer::~Timer() {
    cleanup();
}

Timer::Timer(Timer&& other) noexcept
    : space_(other.space_),
      name_(std::move(other.name_)),
      running_(other.running_),
      has_result_(other.has_result_),
      cpu_start_(other.cpu_start_),
      cpu_stop_(other.cpu_stop_),
      gpu_start_(other.gpu_start_),
      gpu_stop_(other.gpu_stop_) {
    // Prevent double-free
    other.gpu_start_ = nullptr;
    other.gpu_stop_ = nullptr;
}

Timer& Timer::operator=(Timer&& other) noexcept {
    if (this != &other) {
        cleanup();

        space_ = other.space_;
        name_ = std::move(other.name_);
        running_ = other.running_;
        has_result_ = other.has_result_;
        cpu_start_ = other.cpu_start_;
        cpu_stop_ = other.cpu_stop_;
        gpu_start_ = other.gpu_start_;
        gpu_stop_ = other.gpu_stop_;

        // Prevent double-free
        other.gpu_start_ = nullptr;
        other.gpu_stop_ = nullptr;
    }
    return *this;
}

void Timer::cleanup() {
#ifdef __CUDACC__
    if (gpu_start_ != nullptr) {
        cudaEventDestroy(static_cast<cudaEvent_t>(gpu_start_));
        gpu_start_ = nullptr;
    }
    if (gpu_stop_ != nullptr) {
        cudaEventDestroy(static_cast<cudaEvent_t>(gpu_stop_));
        gpu_stop_ = nullptr;
    }
#endif
}

void Timer::start() {
    running_ = true;
    has_result_ = false;

    if (space_ == ExecutionSpace::CPU) {
        cpu_start_ = Clock::now();
    }
#ifdef __CUDACC__
    else {
        cudaEventRecord(gpu_start_, 0);
    }
#endif
}

void Timer::stop() {
    if (!running_) {
        throw std::runtime_error("Timer::stop() called but timer not running");
    }

    if (space_ == ExecutionSpace::CPU) {
        cpu_stop_ = Clock::now();
    }
#ifdef __CUDACC__
    else {
        cudaEventRecord(gpu_stop_, 0);
        cudaEventSynchronize(gpu_stop_);
    }
#endif

    running_ = false;
    has_result_ = true;
}

void Timer::reset() {
    running_ = false;
    has_result_ = false;
}

Real Timer::elapsed() const {
    if (!has_result_) {
        throw std::runtime_error(
            "Timer::elapsed() called but timer has no result. "
            "Call start() and stop() first.");
    }

    if (space_ == ExecutionSpace::CPU) {
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(
            cpu_stop_ - cpu_start_);
        return static_cast<Real>(duration.count()) * 1e-9;
    }
#ifdef __CUDACC__
    else {
        float milliseconds = 0.0f;
        cudaEventElapsedTime(&milliseconds, gpu_start_, gpu_stop_);
        return static_cast<Real>(milliseconds) * 1e-3;
    }
#else
    return 0.0;
#endif
}

Real Timer::elapsedMilliseconds() const {
    return elapsed() * 1000.0;
}

void Timer::print(const std::string& prefix) const {
    std::cout << std::fixed << std::setprecision(6);

    if (!prefix.empty()) {
        std::cout << prefix << " ";
    }

    if (!name_.empty()) {
        std::cout << "[" << name_ << "] ";
    }

    std::cout << "Elapsed time: " << elapsed() << " s";

    if (space_ == ExecutionSpace::GPU) {
        std::cout << " (GPU)";
    } else {
        std::cout << " (CPU)";
    }

    std::cout << std::endl;
}

} // namespace cuFEM
