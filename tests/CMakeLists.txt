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
