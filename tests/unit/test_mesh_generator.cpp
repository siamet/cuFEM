#include <gtest/gtest.h>
#include "cuFEM/MeshGenerator.hpp"

using namespace cuFEM;

// Test fixture for MeshGenerator tests
class MeshGeneratorTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Common setup
    }

    void TearDown() override {
        // Clean up
    }
};

// Test: UnitSquare with 1x1 mesh
TEST_F(MeshGeneratorTest, UnitSquare1x1) {
    auto mesh = MeshGenerator::UnitSquare(1, 1);

    EXPECT_EQ(mesh->numNodes(), 4);
    EXPECT_EQ(mesh->numElements(), 1);
    EXPECT_EQ(mesh->nodesPerElement(), 4);

    // Check node coordinates (row-major ordering: bottom-left, bottom-right, top-left, top-right)
    EXPECT_DOUBLE_EQ(mesh->nodes()(0, 0), 0.0);  // Bottom-left
    EXPECT_DOUBLE_EQ(mesh->nodes()(0, 1), 0.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(1, 0), 1.0);  // Bottom-right
    EXPECT_DOUBLE_EQ(mesh->nodes()(1, 1), 0.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(2, 0), 0.0);  // Top-left
    EXPECT_DOUBLE_EQ(mesh->nodes()(2, 1), 1.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(3, 0), 1.0);  // Top-right
    EXPECT_DOUBLE_EQ(mesh->nodes()(3, 1), 1.0);

    // Check element connectivity (CCW: bottom-left, bottom-right, top-right, top-left)
    EXPECT_EQ(mesh->elements()(0, 0), 0);
    EXPECT_EQ(mesh->elements()(0, 1), 1);
    EXPECT_EQ(mesh->elements()(0, 2), 3);
    EXPECT_EQ(mesh->elements()(0, 3), 2);

    // Check area
    mesh->computeElementVolumes();
    EXPECT_NEAR(mesh->elementVolumes()[0], 1.0, 1e-10);
}

// Test: UnitSquare with 2x2 mesh
TEST_F(MeshGeneratorTest, UnitSquare2x2) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    EXPECT_EQ(mesh->numNodes(), 9);    // (2+1) * (2+1) = 9
    EXPECT_EQ(mesh->numElements(), 4);  // 2 * 2 = 4

    // Each element should have area 0.25 (0.5 x 0.5)
    mesh->computeElementVolumes();
    for (int i = 0; i < 4; ++i) {
        EXPECT_NEAR(mesh->elementVolumes()[i], 0.25, 1e-10);
    }
}

// Test: UnitSquare with 4x4 mesh
TEST_F(MeshGeneratorTest, UnitSquare4x4) {
    auto mesh = MeshGenerator::UnitSquare(4, 4);

    EXPECT_EQ(mesh->numNodes(), 25);   // (4+1) * (4+1) = 25
    EXPECT_EQ(mesh->numElements(), 16); // 4 * 4 = 16

    // Each element should have area 0.0625 (0.25 x 0.25)
    mesh->computeElementVolumes();
    for (int i = 0; i < 16; ++i) {
        EXPECT_NEAR(mesh->elementVolumes()[i], 0.0625, 1e-10);
    }
}

// Test: UnitSquare with non-uniform divisions
TEST_F(MeshGeneratorTest, UnitSquareNonUniform) {
    auto mesh = MeshGenerator::UnitSquare(3, 2);

    EXPECT_EQ(mesh->numNodes(), 12);   // (3+1) * (2+1) = 12
    EXPECT_EQ(mesh->numElements(), 6);  // 3 * 2 = 6

    // Each element should have area = (1/3) * (1/2) = 1/6
    mesh->computeElementVolumes();
    for (int i = 0; i < 6; ++i) {
        EXPECT_NEAR(mesh->elementVolumes()[i], 1.0/6.0, 1e-10);
    }
}

// Test: UnitSquare with invalid parameters
TEST_F(MeshGeneratorTest, UnitSquareInvalidParams) {
    EXPECT_THROW(MeshGenerator::UnitSquare(0, 1), std::invalid_argument);
    EXPECT_THROW(MeshGenerator::UnitSquare(1, 0), std::invalid_argument);
    EXPECT_THROW(MeshGenerator::UnitSquare(-1, 1), std::invalid_argument);
    EXPECT_THROW(MeshGenerator::UnitSquare(1, -1), std::invalid_argument);
}

// Test: Rectangle with custom dimensions
TEST_F(MeshGeneratorTest, RectangleCustomDimensions) {
    auto mesh = MeshGenerator::Rectangle(2, 3, 0.0, 2.0, 0.0, 3.0);

    EXPECT_EQ(mesh->numNodes(), 12);   // (2+1) * (3+1) = 12
    EXPECT_EQ(mesh->numElements(), 6);  // 2 * 3 = 6

    // Check corner nodes
    EXPECT_DOUBLE_EQ(mesh->nodes()(0, 0), 0.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(0, 1), 0.0);

    // Top-right corner: node index = (3+1)*4 - 1 = 11
    EXPECT_NEAR(mesh->nodes()(11, 0), 2.0, 1e-10);
    EXPECT_NEAR(mesh->nodes()(11, 1), 3.0, 1e-10);

    // Each element should have area = (2/2) * (3/3) = 1.0
    mesh->computeElementVolumes();
    for (int i = 0; i < 6; ++i) {
        EXPECT_NEAR(mesh->elementVolumes()[i], 1.0, 1e-10);
    }
}

// Test: Rectangle with negative coordinates
TEST_F(MeshGeneratorTest, RectangleNegativeCoordinates) {
    auto mesh = MeshGenerator::Rectangle(2, 2, -1.0, 1.0, -2.0, 0.0);

    EXPECT_EQ(mesh->numNodes(), 9);
    EXPECT_EQ(mesh->numElements(), 4);

    // Check that mesh spans correct domain
    // Bottom-left corner
    EXPECT_DOUBLE_EQ(mesh->nodes()(0, 0), -1.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(0, 1), -2.0);

    // Top-right corner (node 8)
    EXPECT_DOUBLE_EQ(mesh->nodes()(8, 0), 1.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(8, 1), 0.0);

    // Each element should have area = (2/2) * (2/2) = 1.0
    mesh->computeElementVolumes();
    for (int i = 0; i < 4; ++i) {
        EXPECT_NEAR(mesh->elementVolumes()[i], 1.0, 1e-10);
    }
}

// Test: Rectangle with invalid bounds
TEST_F(MeshGeneratorTest, RectangleInvalidBounds) {
    // xmax <= xmin
    EXPECT_THROW(MeshGenerator::Rectangle(2, 2, 1.0, 0.0, 0.0, 1.0),
                 std::invalid_argument);
    EXPECT_THROW(MeshGenerator::Rectangle(2, 2, 1.0, 1.0, 0.0, 1.0),
                 std::invalid_argument);

    // ymax <= ymin
    EXPECT_THROW(MeshGenerator::Rectangle(2, 2, 0.0, 1.0, 1.0, 0.0),
                 std::invalid_argument);
    EXPECT_THROW(MeshGenerator::Rectangle(2, 2, 0.0, 1.0, 1.0, 1.0),
                 std::invalid_argument);
}

// Test: Boundary nodes are identified correctly
TEST_F(MeshGeneratorTest, BoundaryNodesIdentified) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    // For a 2x2 mesh on unit square:
    // Total nodes = 9, boundary nodes = 8 (all except center)
    EXPECT_EQ(mesh->boundaryNodes().size(), 8);

    // Center node (index 4) should NOT be in boundary
    const auto& boundary = mesh->boundaryNodes();
    EXPECT_EQ(std::find(boundary.begin(), boundary.end(), 4), boundary.end());

    // Corner nodes should be in boundary
    EXPECT_NE(std::find(boundary.begin(), boundary.end(), 0), boundary.end());
    EXPECT_NE(std::find(boundary.begin(), boundary.end(), 2), boundary.end());
    EXPECT_NE(std::find(boundary.begin(), boundary.end(), 6), boundary.end());
    EXPECT_NE(std::find(boundary.begin(), boundary.end(), 8), boundary.end());
}

// Test: Element connectivity is counterclockwise
TEST_F(MeshGeneratorTest, ElementConnectivityCCW) {
    auto mesh = MeshGenerator::UnitSquare(1, 1);

    // For a 1x1 mesh, the single element should connect nodes in CCW order
    // Expected: bottom-left, bottom-right, top-right, top-left
    const auto& elem = mesh->elements().row(0);

    // Get node coordinates
    double x0 = mesh->nodes()(elem[0], 0);
    double y0 = mesh->nodes()(elem[0], 1);
    double x1 = mesh->nodes()(elem[1], 0);
    double y1 = mesh->nodes()(elem[1], 1);
    double x2 = mesh->nodes()(elem[2], 0);
    double y2 = mesh->nodes()(elem[2], 1);

    // Check that we go from bottom-left to bottom-right (x increases, y same)
    EXPECT_GT(x1, x0);
    EXPECT_DOUBLE_EQ(y1, y0);

    // Then to top-right (x same, y increases)
    EXPECT_DOUBLE_EQ(x2, x1);
    EXPECT_GT(y2, y1);
}

// Test: Node numbering is row-major
TEST_F(MeshGeneratorTest, NodeNumberingRowMajor) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    // For row-major ordering, nodes should be numbered bottom to top
    // Bottom row (y=0): nodes 0, 1, 2
    EXPECT_DOUBLE_EQ(mesh->nodes()(0, 1), 0.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(1, 1), 0.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(2, 1), 0.0);

    // Middle row (y=0.5): nodes 3, 4, 5
    EXPECT_DOUBLE_EQ(mesh->nodes()(3, 1), 0.5);
    EXPECT_DOUBLE_EQ(mesh->nodes()(4, 1), 0.5);
    EXPECT_DOUBLE_EQ(mesh->nodes()(5, 1), 0.5);

    // Top row (y=1.0): nodes 6, 7, 8
    EXPECT_DOUBLE_EQ(mesh->nodes()(6, 1), 1.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(7, 1), 1.0);
    EXPECT_DOUBLE_EQ(mesh->nodes()(8, 1), 1.0);
}

// Test: UnitCube throws not implemented error
TEST_F(MeshGeneratorTest, UnitCubeNotImplemented) {
    EXPECT_THROW(MeshGenerator::UnitCube(2, 2, 2), std::runtime_error);
}
