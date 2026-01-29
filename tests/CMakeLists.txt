# cuFEM Tests

# Include Google Test
include(GoogleTest)

# Test executable for Mesh class
add_executable(test_mesh
    unit/test_mesh.cpp
)

target_link_libraries(test_mesh
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_mesh PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_mesh)

# Test executable for MeshGenerator
add_executable(test_mesh_generator
    unit/test_mesh_generator.cpp
)

target_link_libraries(test_mesh_generator
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_mesh_generator PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_mesh_generator)

# Test executable for Utilities
add_executable(test_utils
    unit/test_utils.cpp
)

target_link_libraries(test_utils
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_utils PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_utils)

# Test executable for MeshIO
add_executable(test_mesh_io
    unit/test_mesh_io.cpp
)

target_link_libraries(test_mesh_io
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_mesh_io PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_mesh_io)

# Test executable for FEM module (shape functions, quadrature)
add_executable(test_fem
    unit/test_fem.cpp
)

target_link_libraries(test_fem
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_fem PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_fem)

# Test executable for linear algebra (Vector, SparseMatrix)
add_executable(test_linalg
    unit/test_linalg.cpp
)

target_link_libraries(test_linalg
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_linalg PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_linalg)

# Test executable for Conjugate Gradient solver
add_executable(test_cg
    unit/test_cg.cpp
)

target_link_libraries(test_cg
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_cg PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_cg)

# Integration test for 2D Poisson solver
add_executable(test_poisson_2d
    integration/test_poisson_2d.cpp
)

target_link_libraries(test_poisson_2d
    cuFEM_lib
    GTest::gtest_main
)

target_include_directories(test_poisson_2d PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

# Discover tests
gtest_discover_tests(test_poisson_2d)
