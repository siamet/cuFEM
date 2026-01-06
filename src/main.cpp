#include "cuFEM/Mesh.hpp"
#include "cuFEM/MeshGenerator.hpp"
#include "cuFEM/MeshIO.hpp"
#include "cuFEM/Timer.hpp"
#include "cuFEM/Logger.hpp"
#include <iostream>
#include <iomanip>
#include <filesystem>

int main() {
    using namespace cuFEM;

    std::cout << "cuFEM - GPU-Accelerated Finite Element Method Solver\n";
    std::cout << "====================================================\n\n";

    // Configure logger
    Logger::setLevel(LogLevel::INFO);
    Logger::info("Starting cuFEM demonstration");

    try {
        // Test 1: Mesh generation with timing
        Logger::info("Test 1: Generating and timing mesh creation");

        Timer timer(ExecutionSpace::CPU, "MeshGeneration");
        timer.start();

        auto mesh = MeshGenerator::UnitSquare(100, 100);

        timer.stop();
        Logger::infof("Generated mesh: {} nodes, {} elements",
                      mesh->numNodes(), mesh->numElements());
        timer.print("  ");

        // Test 2: Element volume computation with timing
        Logger::info("\nTest 2: Computing element volumes");

        Timer compute_timer(ExecutionSpace::CPU, "VolumeComputation");
        compute_timer.start();

        mesh->computeElementVolumes();

        compute_timer.stop();
        compute_timer.print("  ");

        // Verify all volumes are correct
        const double expected_area = 1.0 / (100.0 * 100.0);
        double max_error = 0.0;
        for (int i = 0; i < mesh->numElements(); ++i) {
            double error = std::abs(mesh->elementVolumes()[i] - expected_area);
            max_error = std::max(max_error, error);
        }

        std::cout << std::scientific;
        Logger::infof("  Max volume error: {}", max_error);
        std::cout << std::fixed;

        if (max_error < 1e-10) {
            Logger::info("  Volume computation: PASSED");
        } else {
            Logger::warn("  Volume computation: Large error detected");
        }

        // Test 3: Multiple mesh sizes - performance comparison
        Logger::info("\nTest 3: Performance scaling with mesh size");

        std::vector<int> sizes = {10, 20, 50, 100};
        std::cout << "\n  Mesh Size | Nodes    | Elements | Gen Time | Compute Time\n";
        std::cout << "  " << std::string(63, '-') << "\n";

        for (int n : sizes) {
            Timer gen_timer(ExecutionSpace::CPU);
            Timer comp_timer(ExecutionSpace::CPU);

            // Generate
            gen_timer.start();
            auto test_mesh = MeshGenerator::UnitSquare(n, n);
            gen_timer.stop();

            // Compute
            comp_timer.start();
            test_mesh->computeElementVolumes();
            comp_timer.stop();

            std::cout << std::fixed << std::setprecision(3);
            std::cout << "  " << std::setw(9) << n << "x" << n
                      << " | " << std::setw(8) << test_mesh->numNodes()
                      << " | " << std::setw(8) << test_mesh->numElements()
                      << " | " << std::setw(7) << gen_timer.elapsedMilliseconds() << " ms"
                      << " | " << std::setw(11) << comp_timer.elapsedMilliseconds() << " ms"
                      << "\n";
        }

        // Test 4: Scoped timer demo
        Logger::info("\nTest 4: Scoped timer demonstration");
        {
            ScopedTimer scoped(ExecutionSpace::CPU, "ScopedOperation");
            // Simulate work
            auto test_mesh = MeshGenerator::UnitSquare(50, 50);
            test_mesh->computeElementVolumes();
            Logger::info("  Work completed inside scoped timer");
        } // Timer automatically stops and prints here

        // Test 5: Logger levels demo
        Logger::info("\nTest 5: Logger level demonstration");

        Logger::setLevel(LogLevel::DEBUG);
        Logger::debug("This is a DEBUG message (detailed diagnostics)");
        Logger::info("This is an INFO message (general information)");
        Logger::warn("This is a WARN message (potential issues)");
        Logger::error("This is an ERROR message (error conditions)");

        // Reset to INFO
        Logger::setLevel(LogLevel::INFO);
        Logger::debug("This debug message won't appear (filtered)");
        Logger::info("Back to INFO level logging");

        // Test 6: VTK Export demonstration
        Logger::info("\nTest 6: VTK mesh export for visualization");

        // Create output directory
        std::filesystem::create_directories("output");

        // Export a simple mesh
        auto viz_mesh = MeshGenerator::UnitSquare(20, 20);
        viz_mesh->computeElementVolumes();

        Logger::info("  Exporting mesh to VTK format...");
        MeshIO::exportVTK(*viz_mesh, "output/demo_mesh.vtk", true);
        Logger::info("  Created: output/demo_mesh.vtk");
        Logger::info("  Open in ParaView to visualize!");

        // Export a rectangular mesh with custom field
        auto rect_mesh = MeshGenerator::Rectangle(30, 15, 0.0, 3.0, 0.0, 1.5);
        rect_mesh->computeElementVolumes();

        // Create element ID field
        std::vector<Real> element_ids(rect_mesh->numElements());
        for (int i = 0; i < rect_mesh->numElements(); ++i) {
            element_ids[i] = static_cast<Real>(i);
        }

        std::vector<std::pair<std::string, std::vector<Real>>> cell_data = {
            {"ElementVolume", rect_mesh->elementVolumes()},
            {"ElementID", element_ids}
        };

        MeshIO::exportVTKWithFields(*rect_mesh, "output/rectangular_mesh.vtk",
                                    {}, cell_data);
        Logger::info("  Created: output/rectangular_mesh.vtk");

        // Summary
        std::cout << "\n" << std::string(50, '=') << "\n";
        Logger::info("All demonstrations completed successfully!");
        Logger::info("\nGenerated files:");
        Logger::info("  - output/demo_mesh.vtk (20x20 unit square)");
        Logger::info("  - output/rectangular_mesh.vtk (30x15 rectangle)");
        std::cout << std::string(50, '=') << "\n";

        return 0;

    } catch (const std::exception& e) {
        Logger::errorf("Fatal error: {}", e.what());
        return 1;
    }
}
