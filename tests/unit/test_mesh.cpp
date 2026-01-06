#include <gtest/gtest.h>
#include "cuFEM/Mesh.hpp"

using namespace cuFEM;

// Test fixture for Mesh tests
class MeshTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Common setup for tests
    }

    void TearDown() override {
        // Clean up after tests
    }
};

// Test: Constructor with valid parameters
TEST_F(MeshTest, ConstructorValid) {
    Mesh mesh(10, 5, 4);

    EXPECT_EQ(mesh.numNodes(), 10);
    EXPECT_EQ(mesh.numElements(), 5);
    EXPECT_EQ(mesh.nodesPerElement(), 4);
}

// Test: Constructor with invalid node count
TEST_F(MeshTest, ConstructorInvalidNodes) {
    EXPECT_THROW(Mesh(-1, 5, 4), std::invalid_argument);
    EXPECT_THROW(Mesh(0, 5, 4), std::invalid_argument);
}

// Test: Constructor with invalid element count
TEST_F(MeshTest, ConstructorInvalidElements) {
    EXPECT_THROW(Mesh(10, -1, 4), std::invalid_argument);
    EXPECT_THROW(Mesh(10, 0, 4), std::invalid_argument);
}

// Test: Constructor with invalid nodes per element
TEST_F(MeshTest, ConstructorInvalidNodesPerElement) {
    EXPECT_THROW(Mesh(10, 5, -1), std::invalid_argument);
    EXPECT_THROW(Mesh(10, 5, 0), std::invalid_argument);
    EXPECT_THROW(Mesh(10, 5, 2), std::invalid_argument);  // Unsupported type
    EXPECT_THROW(Mesh(10, 5, 5), std::invalid_argument);  // Unsupported type
}

// Test: Constructor with valid element types
TEST_F(MeshTest, ConstructorValidElementTypes) {
    EXPECT_NO_THROW(Mesh(10, 5, 3));  // Triangle
    EXPECT_NO_THROW(Mesh(10, 5, 4));  // Quad/Tet
    EXPECT_NO_THROW(Mesh(10, 5, 6));  // Prism
    EXPECT_NO_THROW(Mesh(10, 5, 8));  // Hex
}

// Test: 2D Triangle area computation
TEST_F(MeshTest, ComputeTriangleArea) {
    // Create a mesh with 1 triangular element
    Mesh mesh(3, 1, 3);

    // Set up an equilateral triangle with side length 2
    mesh.nodes().resize(3, 2);
    mesh.nodes() << 0.0, 0.0,
                    2.0, 0.0,
                    1.0, std::sqrt(3.0);

    mesh.elements().row(0) << 0, 1, 2;

    mesh.computeElementVolumes();

    // Area of equilateral triangle with side 2: sqrt(3)
    const double expected_area = std::sqrt(3.0);
    EXPECT_NEAR(mesh.elementVolumes()[0], expected_area, 1e-10);
}

// Test: 2D Quadrilateral area computation (unit square)
TEST_F(MeshTest, ComputeQuadAreaUnitSquare) {
    Mesh mesh(4, 1, 4);

    // Unit square [0,1] x [0,1]
    mesh.nodes().resize(4, 2);
    mesh.nodes() << 0.0, 0.0,
                    1.0, 0.0,
                    1.0, 1.0,
                    0.0, 1.0;

    mesh.elements().row(0) << 0, 1, 2, 3;

    mesh.computeElementVolumes();

    EXPECT_NEAR(mesh.elementVolumes()[0], 1.0, 1e-10);
}

// Test: 2D Quadrilateral area computation (rectangle)
TEST_F(MeshTest, ComputeQuadAreaRectangle) {
    Mesh mesh(4, 1, 4);

    // Rectangle [0,3] x [0,2]
    mesh.nodes().resize(4, 2);
    mesh.nodes() << 0.0, 0.0,
                    3.0, 0.0,
                    3.0, 2.0,
                    0.0, 2.0;

    mesh.elements().row(0) << 0, 1, 2, 3;

    mesh.computeElementVolumes();

    EXPECT_NEAR(mesh.elementVolumes()[0], 6.0, 1e-10);
}

// Test: 3D Tetrahedron volume computation
TEST_F(MeshTest, ComputeTetrahedronVolume) {
    Mesh mesh(4, 1, 4);

    // Unit tetrahedron
    mesh.nodes().resize(4, 3);
    mesh.nodes() << 0.0, 0.0, 0.0,
                    1.0, 0.0, 0.0,
                    0.0, 1.0, 0.0,
                    0.0, 0.0, 1.0;

    mesh.elements().row(0) << 0, 1, 2, 3;

    mesh.computeElementVolumes();

    // Volume = 1/6
    EXPECT_NEAR(mesh.elementVolumes()[0], 1.0/6.0, 1e-10);
}

// Test: 3D Hexahedron volume computation (unit cube)
TEST_F(MeshTest, ComputeHexahedronVolume) {
    Mesh mesh(8, 1, 8);

    // Unit cube [0,1]^3
    mesh.nodes().resize(8, 3);
    mesh.nodes() << 0.0, 0.0, 0.0,  // 0
                    1.0, 0.0, 0.0,  // 1
                    1.0, 1.0, 0.0,  // 2
                    0.0, 1.0, 0.0,  // 3
                    0.0, 0.0, 1.0,  // 4
                    1.0, 0.0, 1.0,  // 5
                    1.0, 1.0, 1.0,  // 6
                    0.0, 1.0, 1.0;  // 7

    mesh.elements().row(0) << 0, 1, 2, 3, 4, 5, 6, 7;

    mesh.computeElementVolumes();

    EXPECT_NEAR(mesh.elementVolumes()[0], 1.0, 1e-10);
}

// Test: computeElementVolumes() without initialized nodes
TEST_F(MeshTest, ComputeVolumesUninitializedNodes) {
    Mesh mesh(4, 1, 4);
    // Don't set nodes

    EXPECT_THROW(mesh.computeElementVolumes(), std::runtime_error);
}

// Test: Negative volume detection
TEST_F(MeshTest, NegativeVolumeDetection) {
    Mesh mesh(4, 1, 4);

    // Create a quad with reversed winding (negative area)
    mesh.nodes().resize(4, 2);
    mesh.nodes() << 0.0, 0.0,
                    0.0, 1.0,  // Reversed order
                    1.0, 1.0,
                    1.0, 0.0;

    mesh.elements().row(0) << 0, 1, 2, 3;

    // Should still compute positive area (uses absolute value)
    EXPECT_NO_THROW(mesh.computeElementVolumes());
    EXPECT_GT(mesh.elementVolumes()[0], 0.0);
}

// Test: Boundary nodes accessor
TEST_F(MeshTest, BoundaryNodesAccessor) {
    Mesh mesh(4, 1, 4);

    // Add some boundary nodes
    mesh.boundaryNodes().push_back(0);
    mesh.boundaryNodes().push_back(1);
    mesh.boundaryNodes().push_back(2);

    EXPECT_EQ(mesh.boundaryNodes().size(), 3);
    EXPECT_EQ(mesh.boundaryNodes()[0], 0);
    EXPECT_EQ(mesh.boundaryNodes()[1], 1);
    EXPECT_EQ(mesh.boundaryNodes()[2], 2);
}
