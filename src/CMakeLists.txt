# cuFEM library sources

# Mesh module
add_library(cuFEM_mesh
    mesh/Mesh.cpp
    mesh/MeshGenerator.cpp
    mesh/MeshIO.cpp
)

target_include_directories(cuFEM_mesh PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(cuFEM_mesh PUBLIC
    Eigen3::Eigen
)

# Utilities module
add_library(cuFEM_utils
    utils/Timer.cpp
    utils/Logger.cpp
)

target_include_directories(cuFEM_utils PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(cuFEM_utils PUBLIC
    CUDA::cudart
)

# Main cuFEM library (will contain all modules)
add_library(cuFEM_lib
    mesh/Mesh.cpp
    mesh/MeshGenerator.cpp
    mesh/MeshIO.cpp
    utils/Timer.cpp
    utils/Logger.cpp
    assembly/Assembler.cpp
    assembly/PoissonProblem.cpp
)

target_include_directories(cuFEM_lib PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(cuFEM_lib PUBLIC
    Eigen3::Eigen
    CUDA::cudart
    cuFEM_utils
)

# Update main executable to link against library
target_link_libraries(cuFEM PRIVATE cuFEM_lib)
