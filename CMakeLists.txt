cmake_minimum_required(VERSION 3.20)
project(cuFEM LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(cuFEM src/main.cpp)


#Find packages
find_package(CUDAToolkit REQUIRED)
find_package(Eigen3 3.3 REQUIRED NO_MODULE)
target_link_libraries(cuFEM PRIVATE Eigen3::Eigen)
target_compile_features(cuFEM PRIVATE cxx_std_17)

# Google Test
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)


#Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native")
set(CMAKE_CUDA_FLAGS "${CMAKE_CUDA_FLAGS} --expt-relaxed-constexpr")


#CUDA architectures ( to adjust according to your GPU )
set(CMAKE_CUDA_ARCHITECTURES 70 75 80 86)


#Include directories
include_directories(
    ${PROJECT_SOURCE_DIR}/include
)

#Subdirectories
add_subdirectory(src)
add_subdirectory(tests)
add_subdirectory(examples)


#Enable testing
enable_testing()