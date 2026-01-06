#pragma once

#include <iostream>

#ifdef __CUDACC__
#include <cuda_runtime.h>
#include <sstream>
#include <stdexcept>

namespace cuFEM {

/**
 * @brief Check CUDA error and throw exception if error occurred
 *
 * @param err CUDA error code
 * @param file Source file name
 * @param line Source line number
 * @throws std::runtime_error If CUDA error occurred
 */
inline void checkCudaError(cudaError_t err, const char* file, int line) {
    if (err != cudaSuccess) {
        std::ostringstream oss;
        oss << "CUDA Error at " << file << ":" << line << "\n"
            << "  " << cudaGetErrorName(err) << ": "
            << cudaGetErrorString(err);
        throw std::runtime_error(oss.str());
    }
}

/**
 * @brief Check last CUDA error and throw exception if error occurred
 *
 * Useful after kernel launches to check for errors.
 *
 * @param file Source file name
 * @param line Source line number
 * @throws std::runtime_error If CUDA error occurred
 */
inline void checkLastCudaError(const char* file, int line) {
    cudaError_t err = cudaGetLastError();
    if (err != cudaSuccess) {
        checkCudaError(err, file, line);
    }
}

/**
 * @brief Print CUDA device properties
 *
 * @param device Device ID (default: 0)
 */
inline void printDeviceInfo(int device = 0) {
    cudaDeviceProp prop;
    cudaError_t err = cudaGetDeviceProperties(&prop, device);
    if (err != cudaSuccess) {
        std::cerr << "Failed to get device properties: "
                  << cudaGetErrorString(err) << std::endl;
        return;
    }

    std::cout << "CUDA Device " << device << ": " << prop.name << "\n";
    std::cout << "  Compute Capability: " << prop.major << "." << prop.minor << "\n";
    std::cout << "  Total Global Memory: "
              << (prop.totalGlobalMem / (1024.0 * 1024.0 * 1024.0))
              << " GB\n";
    std::cout << "  Multiprocessors: " << prop.multiProcessorCount << "\n";
    std::cout << "  Max Threads per Block: " << prop.maxThreadsPerBlock << "\n";
    std::cout << "  Max Threads per Multiprocessor: "
              << prop.maxThreadsPerMultiProcessor << "\n";
    std::cout << "  Warp Size: " << prop.warpSize << "\n";
    std::cout << "  Memory Clock Rate: " << (prop.memoryClockRate / 1e6)
              << " GHz\n";
    std::cout << "  Memory Bus Width: " << prop.memoryBusWidth << " bits\n";
    std::cout << "  Peak Memory Bandwidth: "
              << (2.0 * prop.memoryClockRate * (prop.memoryBusWidth / 8) / 1.0e6)
              << " GB/s\n";
    std::cout << std::endl;
}

/**
 * @brief Get recommended grid and block dimensions for 1D problem
 *
 * @param n Problem size
 * @param block_size Output: recommended block size
 * @param grid_size Output: recommended grid size
 * @param max_block_size Maximum block size to consider (default: 256)
 */
inline void getLaunchConfig1D(int n, int& block_size, int& grid_size,
                              int max_block_size = 256) {
    int device;
    cudaGetDevice(&device);

    cudaDeviceProp prop;
    cudaGetDeviceProperties(&prop, device);

    // Choose block size (prefer 256 for good occupancy)
    block_size = std::min(max_block_size, prop.maxThreadsPerBlock);

    // Calculate grid size
    grid_size = (n + block_size - 1) / block_size;
}

} // namespace cuFEM

/**
 * @brief Macro to check CUDA runtime API calls
 *
 * Usage: CUDA_CHECK(cudaMalloc(&ptr, size));
 */
#define CUDA_CHECK(call) \
    cuFEM::checkCudaError((call), __FILE__, __LINE__)

/**
 * @brief Macro to check for errors after kernel launch
 *
 * Usage:
 * myKernel<<<grid, block>>>(args...);
 * CUDA_CHECK_LAST();
 */
#define CUDA_CHECK_LAST() \
    cuFEM::checkLastCudaError(__FILE__, __LINE__)

/**
 * @brief Macro to launch kernel and check for errors
 *
 * Usage: CUDA_KERNEL_LAUNCH(myKernel, grid, block, args...);
 */
#define CUDA_KERNEL_LAUNCH(kernel, grid, block, ...) \
    do { \
        kernel<<<grid, block>>>(__VA_ARGS__); \
        CUDA_CHECK_LAST(); \
        CUDA_CHECK(cudaDeviceSynchronize()); \
    } while(0)

#else
// Stub definitions when CUDA is not available

namespace cuFEM {
inline void printDeviceInfo(int device = 0) {
    std::cerr << "CUDA not available - cannot print device info" << std::endl;
}
}

#define CUDA_CHECK(call) \
    do { \
        throw std::runtime_error("CUDA not available"); \
    } while(0)

#define CUDA_CHECK_LAST() \
    do { \
        throw std::runtime_error("CUDA not available"); \
    } while(0)

#define CUDA_KERNEL_LAUNCH(kernel, grid, block, ...) \
    do { \
        throw std::runtime_error("CUDA not available"); \
    } while(0)

#endif // __CUDACC__
