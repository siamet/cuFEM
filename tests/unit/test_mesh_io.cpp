#include <gtest/gtest.h>
#include "cuFEM/MeshIO.hpp"
#include "cuFEM/MeshGenerator.hpp"
#include <fstream>
#include <filesystem>

using namespace cuFEM;

class MeshIOTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create output directory if it doesn't exist
        std::filesystem::create_directories("test_output");
    }

    void TearDown() override {
        // Clean up test files (optional - comment out to inspect files)
        // std::filesystem::remove_all("test_output");
    }

    // Helper to check if file exists and has content
    bool fileExistsWithContent(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) return false;

        file.seekg(0, std::ios::end);
        return file.tellg() > 0;
    }

    // Helper to count lines in file
    int countLines(const std::string& filename) {
        std::ifstream file(filename);
        int count = 0;
        std::string line;
        while (std::getline(file, line)) {
            ++count;
        }
        return count;
    }

    // Helper to check if file contains string
    bool fileContains(const std::string& filename, const std::string& search) {
        std::ifstream file(filename);
        std::string line;
        while (std::getline(file, line)) {
            if (line.find(search) != std::string::npos) {
                return true;
            }
        }
        return false;
    }
};

// Test: Export simple 2D mesh
TEST_F(MeshIOTest, Export2DMeshBasic) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);
    mesh->computeElementVolumes();

    std::string filename = "test_output/mesh_2d_basic.vtk";
    EXPECT_NO_THROW(MeshIO::exportVTK(*mesh, filename));

    EXPECT_TRUE(fileExistsWithContent(filename));
}

// Test: Export 2D mesh without volumes
TEST_F(MeshIOTest, Export2DMeshNoVolumes) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    std::string filename = "test_output/mesh_2d_no_volumes.vtk";
    EXPECT_NO_THROW(MeshIO::exportVTK(*mesh, filename, false));

    EXPECT_TRUE(fileExistsWithContent(filename));
}

// Test: VTK file has correct header
TEST_F(MeshIOTest, VTKFileHeader) {
    auto mesh = MeshGenerator::UnitSquare(1, 1);

    std::string filename = "test_output/mesh_header.vtk";
    MeshIO::exportVTK(*mesh, filename);

    EXPECT_TRUE(fileContains(filename, "# vtk DataFile"));
    EXPECT_TRUE(fileContains(filename, "ASCII"));
    EXPECT_TRUE(fileContains(filename, "DATASET UNSTRUCTURED_GRID"));
}

// Test: VTK file has POINTS section
TEST_F(MeshIOTest, VTKFilePoints) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    std::string filename = "test_output/mesh_points.vtk";
    MeshIO::exportVTK(*mesh, filename);

    EXPECT_TRUE(fileContains(filename, "POINTS 9"));  // 3x3 nodes
}

// Test: VTK file has CELLS section
TEST_F(MeshIOTest, VTKFileCells) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    std::string filename = "test_output/mesh_cells.vtk";
    MeshIO::exportVTK(*mesh, filename);

    EXPECT_TRUE(fileContains(filename, "CELLS 4"));  // 4 elements
}

// Test: VTK file has CELL_TYPES section
TEST_F(MeshIOTest, VTKFileCellTypes) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    std::string filename = "test_output/mesh_cell_types.vtk";
    MeshIO::exportVTK(*mesh, filename);

    EXPECT_TRUE(fileContains(filename, "CELL_TYPES 4"));
    EXPECT_TRUE(fileContains(filename, "9"));  // VTK_QUAD type
}

// Test: VTK file includes volume data
TEST_F(MeshIOTest, VTKFileWithVolumes) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);
    mesh->computeElementVolumes();

    std::string filename = "test_output/mesh_with_volumes.vtk";
    MeshIO::exportVTK(*mesh, filename, true);

    EXPECT_TRUE(fileContains(filename, "CELL_DATA 4"));
    EXPECT_TRUE(fileContains(filename, "ElementVolume"));
}

// Test: Export larger mesh
TEST_F(MeshIOTest, ExportLargerMesh) {
    auto mesh = MeshGenerator::UnitSquare(10, 10);
    mesh->computeElementVolumes();

    std::string filename = "test_output/mesh_10x10.vtk";
    EXPECT_NO_THROW(MeshIO::exportVTK(*mesh, filename));

    EXPECT_TRUE(fileExistsWithContent(filename));
    EXPECT_TRUE(fileContains(filename, "POINTS 121"));
    EXPECT_TRUE(fileContains(filename, "CELLS 100"));
}

// Test: Export rectangular mesh
TEST_F(MeshIOTest, ExportRectangularMesh) {
    auto mesh = MeshGenerator::Rectangle(5, 3, 0.0, 2.0, 0.0, 1.0);
    mesh->computeElementVolumes();

    std::string filename = "test_output/mesh_rectangle.vtk";
    EXPECT_NO_THROW(MeshIO::exportVTK(*mesh, filename));

    EXPECT_TRUE(fileExistsWithContent(filename));
    EXPECT_TRUE(fileContains(filename, "POINTS 24"));   // 6x4
    EXPECT_TRUE(fileContains(filename, "CELLS 15"));    // 5x3
}

// Test: Export with custom field data
TEST_F(MeshIOTest, ExportWithCustomFields) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);
    mesh->computeElementVolumes();

    // Create custom cell data
    std::vector<Real> element_ids(4);
    for (int i = 0; i < 4; ++i) {
        element_ids[i] = static_cast<Real>(i);
    }

    std::vector<std::pair<std::string, std::vector<Real>>> cell_data = {
        {"ElementVolume", mesh->elementVolumes()},
        {"ElementID", element_ids}
    };

    std::string filename = "test_output/mesh_custom_fields.vtk";
    EXPECT_NO_THROW(MeshIO::exportVTKWithFields(*mesh, filename, {}, cell_data));

    EXPECT_TRUE(fileContains(filename, "CELL_DATA"));
    EXPECT_TRUE(fileContains(filename, "ElementVolume"));
    EXPECT_TRUE(fileContains(filename, "ElementID"));
}

// Test: Export mesh with uninitialized nodes throws error
TEST_F(MeshIOTest, ExportUninitializedMeshThrows) {
    Mesh mesh(4, 1, 4);
    // Don't initialize nodes

    std::string filename = "test_output/uninitialized_mesh.vtk";
    EXPECT_THROW(MeshIO::exportVTK(mesh, filename), std::runtime_error);
}

// Test: Export with mismatched field data size throws error
TEST_F(MeshIOTest, ExportMismatchedFieldSizeThrows) {
    auto mesh = MeshGenerator::UnitSquare(2, 2);

    // Wrong size cell data (should be 4, not 5)
    std::vector<Real> wrong_size_data(5, 1.0);
    std::vector<std::pair<std::string, std::vector<Real>>> cell_data = {
        {"WrongSize", wrong_size_data}
    };

    std::string filename = "test_output/mismatched_size.vtk";
    EXPECT_THROW(MeshIO::exportVTKWithFields(*mesh, filename, {}, cell_data),
                 std::runtime_error);
}

// Test: Invalid filename handling
TEST_F(MeshIOTest, InvalidFilenameThrows) {
    auto mesh = MeshGenerator::UnitSquare(1, 1);

    // Try to write to an invalid/protected location
    std::string filename = "/root/invalid_path/mesh.vtk";
    EXPECT_THROW(MeshIO::exportVTK(*mesh, filename), std::runtime_error);
}

// Test: Gmsh import not implemented
TEST_F(MeshIOTest, GmshImportNotImplemented) {
    EXPECT_THROW(MeshIO::importGmsh("nonexistent.msh"), std::runtime_error);
}

// Test: 3D mesh export (if/when implemented)
TEST_F(MeshIOTest, Export3DMeshBasic) {
    // Create a simple 3D mesh manually
    Mesh mesh3d(8, 1, 8);
    mesh3d.nodes().resize(8, 3);

    // Unit cube vertices
    mesh3d.nodes() << 0.0, 0.0, 0.0,
                      1.0, 0.0, 0.0,
                      1.0, 1.0, 0.0,
                      0.0, 1.0, 0.0,
                      0.0, 0.0, 1.0,
                      1.0, 0.0, 1.0,
                      1.0, 1.0, 1.0,
                      0.0, 1.0, 1.0;

    mesh3d.elements().row(0) << 0, 1, 2, 3, 4, 5, 6, 7;

    std::string filename = "test_output/mesh_3d.vtk";
    EXPECT_NO_THROW(MeshIO::exportVTK(mesh3d, filename, false));

    EXPECT_TRUE(fileExistsWithContent(filename));
    EXPECT_TRUE(fileContains(filename, "POINTS 8"));
    EXPECT_TRUE(fileContains(filename, "12"));  // VTK_HEXAHEDRON
}
