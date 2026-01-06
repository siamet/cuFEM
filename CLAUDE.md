# CLAUDE.md - AI Development Context

This file provides comprehensive guidance to Claude Code when working with this repository. It defines coding standards, development practices, and project-specific context that should persist across all sessions.

## 🎯 Quick Session Start
- Use `/status` to check current progress and priorities
- Use `/prime` for comprehensive project analysis and context updates
- Current development focus: **Phase 1 Foundation - Initial Implementation**
- Active development phase: **Phase 1: Foundation & Core Architecture**

---

## 🧱 Core Development Philosophy

### KISS (Keep It Simple, Stupid)
Simplicity should be a key goal in design. Choose straightforward solutions over complex ones whenever possible. Simple solutions are easier to understand, maintain, and debug.

### YAGNI (You Aren't Gonna Need It)
Avoid building functionality on speculation. Implement features only when they are needed, not when you anticipate they might be useful in the future.

### Design Principles
- **Dependency Inversion**: High-level modules should not depend on low-level modules. Both should depend on abstractions.
- **Open/Closed Principle**: Software entities should be open for extension but closed for modification.
- **Single Responsibility**: Each function, class, and module should have one clear purpose.
- **Fail Fast**: Check for potential errors early and raise exceptions immediately when issues occur.

---

## 🏗️ Code Structure & Standards

### File and Function Limits
- **Files should be under 500 lines**. If approaching this limit, refactor by splitting into modules/components
- **Functions should be under 50 lines** with a single, clear responsibility
- **Classes/Components should be under 100 lines** and represent a single concept or entity
- **Line length should be max 100-120 characters** (following project linting rules)
- **Use project-specific environment** (virtual env, node_modules, etc.) for all commands

### Code Organization
- **Organize code into clearly separated modules/components**, grouped by feature or responsibility
- **Follow consistent directory structure** as defined in project architecture
- **Maintain clear separation of concerns** between layers (UI, business logic, data)

---

## 🛠️ Technology Stack & Environment
**[Last updated: 2026-01-06]**

### Primary Technologies
- **Language**: C++17 (primary language for CPU code)
- **GPU Framework**: CUDA 12.4+ (GPU acceleration, nvcc compiler)
- **Build System**: CMake 3.20+
- **Linear Algebra**: Eigen3 (CPU reference implementations)
- **Testing**: Google Test (planned for unit/integration tests)
- **Documentation**: Doxygen (API documentation generation)

### Development Environment
**Environment Management**: Conda (CUDA toolkit environment)
**Build Tool**: CMake with CUDA support
**GPU Architectures**: Compute capability 70, 75, 80, 86 (Volta, Turing, Ampere)

### Essential Commands
```bash
# Project build commands
mkdir build && cd build
cmake ..
make -j8

# Run examples (when implemented)
./examples/poisson_2d --nx 256 --ny 256 --gpu
./examples/benchmark --sizes 64,128,256,512

# Testing
ctest --verbose
ctest --output-on-failure

# Profiling (NVIDIA tools)
nsys profile --stats=true ./examples/poisson_2d --gpu
ncu --set full ./examples/poisson_2d --gpu

# Formatting (when configured)
clang-format -i src/**/*.cpp include/**/*.hpp
```

---

## 📋 Style & Conventions

### Code Style
- **Follow language-specific best practices** (PEP 8 for Python, ESLint for JS/TS, etc.)
- **Use type annotations** where supported (TypeScript, Python type hints, etc.)
- **Prefer explicit over implicit** - make intentions clear in any language
- **Use descriptive names** that explain purpose and context

### Naming Conventions
**C++/CUDA Project Standards:**
- **Variables/Functions**: camelCase (e.g., `numNodes()`, `computeElementVolumes()`)
- **Classes/Structs**: PascalCase (e.g., `Mesh`, `SolverStatus`, `CSRMatrix`)
- **Namespaces**: camelCase (e.g., `cuFEM`)
- **Constants/Enums**: PascalCase for enum values (e.g., `ExecutionSpace::CPU`)
- **Type Aliases**: PascalCase (e.g., `Real`, `Index`, `UniquePtr`)
- **Files**: PascalCase for headers (e.g., `Mesh.hpp`, `Types.hpp`), lowercase for implementation (e.g., `mesh.cpp`)
- **Directories**: lowercase (e.g., `mesh/`, `linalg/`, `cuda/`)
- **CUDA Files**: `.cu` extension for implementations, `.cuh` for headers

### Documentation Standards
**C++ Doxygen Format:**
```cpp
/**
 * @brief Brief description of function purpose
 *
 * Detailed description if needed.
 *
 * @param param1 Description of parameter
 * @param param2 Description of parameter
 * @return Description of return value
 * @throws std::runtime_error When validation fails
 *
 * @note Any special notes or performance considerations
 */

/**
 * @brief Mesh data structure for FEM problems
 *
 * This class stores node coordinates, element connectivity,
 * and boundary condition information for finite element meshes.
 */
class Mesh {
    // ...
};
```

---

## 🧪 Testing Strategy

### Test-Driven Development (TDD)
1. **Write tests first** - Define expected behavior before implementation
2. **Run tests and confirm they fail** - Ensure tests are actually testing something
3. **Write minimal code** to make tests pass
4. **Refactor** while keeping tests green

### Test Organization
- **Unit tests** (`tests/unit/`): Test individual functions and classes in isolation
  - Mesh operations, shape functions, quadrature rules
  - Sparse matrix operations, vector operations
- **Integration tests** (`tests/integration/`): Test component interactions
  - Full assembly pipeline, solver convergence
  - CPU vs GPU result validation
- **Benchmarks** (`tests/benchmarks/`): Performance regression testing
  - SpMV throughput, assembly time, solver iterations
- **Test file naming**: `test_[module_name].cpp` using Google Test framework

---

## 🔧 Project-Specific Context
**[Last updated: 2026-01-06 by /prime command]**

### Current Architecture

**cuFEM** is a GPU-accelerated Finite Element Method solver designed for solving partial differential equations (Poisson, Heat, Linear Elasticity). The architecture follows a layered design:

```
User Interface → Problem Definition → Assembly → Solver → Post-Processing
     (CLI)         (Mesh + BCs)      (CPU/GPU)  (CG/GMRES)   (VTK export)
```

**Key Design Patterns:**
- **Dependency Inversion**: Abstract interfaces for `Assembler` and `Solver`
- **Strategy Pattern**: Switchable execution spaces (CPU vs GPU)
- **Template-based polymorphism**: Compile-time type flexibility
- **RAII**: Smart pointers for memory management

### Key Files and Directories

**Core Headers** (`include/cuFEM/`):
- `Types.hpp` - Type aliases (Real, Index), enums (ExecutionSpace), utility structs
- `Mesh.hpp` - Mesh data structure (nodes, elements, boundary conditions)

**Source Modules** (`src/`):
- `mesh/` - Mesh generation, I/O (Gmsh, VTK formats)
- `fem/` - Element shape functions, quadrature rules, basis functions
- `assembly/` - Element matrix computation and global assembly (CPU/GPU)
- `linalg/` - Sparse matrices (CSR), solvers (CG, GMRES), preconditioners
- `cuda/` - CUDA kernels (SpMV, assembly, vector operations)
- `utils/` - Timing, logging, configuration management

**Tests** (`tests/`):
- `unit/` - Component-level tests (currently empty, to be implemented)
- `integration/` - End-to-end validation tests
- `benchmarks/` - Performance regression tracking

**Documentation** (`docs/`):
- `TDD.md` - Complete technical design document with mathematical foundation
- `ROADMAP.md` - Comprehensive project roadmap

### Project Mathematical Foundation

**Target Problems:**
1. **2D/3D Poisson Equation**: -∇²u = f (electrostatics, heat conduction)
2. **Heat Equation**: ∂u/∂t - α∇²u = 0 (transient thermal analysis)
3. **Linear Elasticity**: Structural mechanics (planned)

**Weak Form Discretization:**
- Galerkin finite element method
- Lagrange basis functions (linear elements, quadratic planned)
- Gaussian quadrature for numerical integration
- Assembly produces sparse linear system: Ku = F

**Iterative Solvers:**
- Conjugate Gradient (for SPD matrices)
- GMRES with restart (for general matrices)
- Preconditioners: Jacobi, ILU(0)

### External Dependencies

**Required:**
- **CUDA Toolkit 12.0+**: GPU compilation and runtime
- **Eigen3**: CPU reference implementations and matrix operations
- **CMake 3.20+**: Build system with CUDA support

**Optional/Planned:**
- **Google Test**: Unit and integration testing framework
- **cuSPARSE**: Optimized GPU sparse matrix operations
- **MPI**: Multi-GPU domain decomposition
- **pybind11**: Python bindings for easier usage
- **Doxygen**: API documentation generation

### Data Structures

**CSR (Compressed Sparse Row) Format:**
```cpp
struct CSRMatrix {
    int n_rows, n_cols, nnz;
    int* row_ptr;      // Size: n_rows + 1
    int* col_idx;      // Size: nnz
    double* values;    // Size: nnz
};
```

**Mesh Representation:**
```cpp
class Mesh {
    Eigen::MatrixXd nodes_;           // Node coordinates [x,y,z]
    Eigen::MatrixXi elements_;        // Element connectivity
    std::vector<Index> boundary_nodes_; // BC markers
    std::vector<Real> element_volumes_; // Cached volumes
};
```

---

## 🚨 Error Handling & Logging

### Exception Best Practices
- **Use language-specific exception types** rather than generic errors
- **Provide meaningful error messages** that help with debugging
- **Log errors with context** including relevant data for diagnosis
- **Fail fast** - validate inputs early and handle errors gracefully

### Logging Strategy
**C++ Logging (to be implemented in src/utils/Logger.hpp):**
```cpp
// Planned logging interface
Logger::debug("Element matrix size: {}", matrix.size());
Logger::info("Solver converged in {} iterations", iter_count);
Logger::warn("GPU memory allocation approaching limit");
Logger::error("CUDA kernel launch failed: {}", cudaGetErrorString(err));

// Performance logging
Timer timer;
timer.start();
// ... operation ...
timer.stop();
Logger::info("Assembly time: {:.3f}s", timer.elapsed());
```

**CUDA Error Checking:**
```cpp
// Macro for CUDA error checking (from src/cuda/utils.cuh)
#define CUDA_CHECK(call) do { \
    cudaError_t err = call; \
    if (err != cudaSuccess) { \
        std::cerr << "CUDA Error: " << cudaGetErrorString(err) \
                  << " at " << __FILE__ << ":" << __LINE__ << std::endl; \
        std::exit(EXIT_FAILURE); \
    } \
} while(0)

// Usage
CUDA_CHECK(cudaMalloc(&d_ptr, size));
CUDA_CHECK(cudaMemcpy(d_ptr, h_ptr, size, cudaMemcpyHostToDevice));
```

---

## 🔄 Development Workflow

### Git Workflow
- **Feature branches** for all new development
- **Descriptive commit messages** following conventional format
- **Small, focused commits** that represent single logical changes
- **Pull request reviews** before merging to main

### Branch Strategy
```bash
main              # Production-ready code
develop           # Integration branch for features
feature/[name]    # Individual feature development
hotfix/[name]     # Critical production fixes
```

### Commit Message Format
```
type(scope): brief description

Detailed explanation if needed

- List any breaking changes
- Reference related issues (#123)

Types: feat, fix, docs, style, refactor, test, chore
```

---

## 🛡️ Security & Performance

### Security Guidelines (C++/CUDA)
- **Never commit secrets** - no hardcoded API keys, credentials, or tokens
- **Validate all inputs** - check array bounds, mesh dimensions, solver parameters
- **Memory safety**:
  - Use RAII and smart pointers to prevent leaks
  - Check CUDA allocations for success before use
  - Validate pointer validity before dereferencing
  - Use std::vector bounds checking in debug builds
- **Integer overflow protection**: Validate mesh sizes, DOF counts
- **CUDA-specific security**:
  - Validate kernel launch parameters (grid/block dimensions)
  - Check device memory limits before allocation
  - Sanitize user-provided configuration files

### Performance Considerations (GPU Computing)

**Memory Optimization:**
- **Coalesced memory access**: Align GPU memory accesses to 128-byte boundaries
- **Minimize CPU-GPU transfers**: Batch data movement, use pinned memory
- **Shared memory usage**: Cache frequently accessed data in on-chip memory
- **Avoid bank conflicts**: Pad shared memory arrays appropriately

**Kernel Optimization:**
- **Occupancy**: Balance register usage, shared memory, and thread block size
- **Divergence**: Minimize warp divergence in conditional branches
- **Instruction-level parallelism**: Unroll loops when beneficial
- **Kernel fusion**: Combine operations to reduce memory bandwidth

**CPU Performance:**
- **Cache-friendly data structures**: Use CSR format, contiguous arrays
- **SIMD vectorization**: Enable compiler auto-vectorization (-march=native)
- **Loop optimization**: Minimize indirection, enable loop fusion

**Profiling Strategy:**
- **Always profile first**: Use Nsight Systems/Compute before optimizing
- **Identify bottlenecks**: Memory-bound vs compute-bound kernels
- **Measure bandwidth**: Compare achieved vs theoretical peak
- **Track metrics**: Occupancy, warp efficiency, memory throughput

---

## 📚 Development Commands & Tools

### Essential Development Commands
```bash
# Initial setup
cd /home/eng/Projects/cuFEM
mkdir -p build && cd build

# Configure and build
cmake ..
make -j8

# Run main executable (when implemented)
./cuFEM

# Run tests (when implemented)
cd build
ctest --verbose
ctest --output-on-failure

# Clean rebuild
cd build
rm -rf *
cmake ..
make -j8

# Check CUDA availability
nvcc --version
nvidia-smi
```

### Debugging Tools
- **C++ Debugger**: GDB, LLDB, or IDE debuggers (VSCode, CLion)
  - `gdb ./cuFEM`, `break main`, `run`, `backtrace`
- **CUDA Debugging**: cuda-gdb for device code debugging
  - `cuda-gdb ./cuFEM`
- **Memory Debugging**:
  - Valgrind for CPU memory leaks: `valgrind --leak-check=full ./cuFEM`
  - cuda-memcheck for GPU memory issues: `cuda-memcheck ./cuFEM`
- **Profiling Tools**:
  - NVIDIA Nsight Systems: Timeline analysis and CPU-GPU interactions
  - NVIDIA Nsight Compute: Detailed kernel-level profiling
  - nvprof (legacy): Basic profiling metrics
- **Build verbosity**: `make VERBOSE=1` to see full compilation commands

---

## 🎯 Current Development Context
**[Last updated: 2026-01-06 by /prime command]**

### Active Phase
**Phase**: Phase 1 - Foundation
**Focus**: Project structure, basic data structures, and build system
**Progress**: ~15% complete (project skeleton created, minimal implementation)

### Project Status

**Completed:**
- ✅ Project directory structure created
- ✅ CMake build configuration with CUDA support
- ✅ Basic type definitions (Types.hpp)
- ✅ Mesh class declaration (Mesh.hpp)
- ✅ Main entry point placeholder
- ✅ Git repository initialized
- ✅ Documentation framework (README, TDD, CLAUDE.md)

**In Progress:**
- 🔄 Phase 1 implementation (Mesh, basic data structures)

**Not Yet Started:**
- ⏸️ Mesh implementation (src/mesh/)
- ⏸️ FEM module (shape functions, quadrature)
- ⏸️ Assembly layer (CPU/GPU)
- ⏸️ Linear algebra module (sparse matrices, solvers)
- ⏸️ CUDA kernels
- ⏸️ Testing framework setup
- ⏸️ Example programs

### Recent Decisions
**[Technical decisions and their rationale]**
- **2026-01-06**: Using Eigen3 for CPU linear algebra (standard, well-tested library)
- **2026-01-06**: C++17 as language standard (modern features without C++20 complexity)
- **2026-01-06**: CSR format for sparse matrices (standard for GPU SpMV operations)
- **2026-01-06**: Template-based execution space selection (compile-time polymorphism)

### Next Priorities
1. **Implement Mesh class** (src/mesh/Mesh.cpp)
   - Constructor implementation
   - computeElementVolumes() method
   - Basic validation and error checking

2. **Create simple mesh generator** (src/mesh/MeshGenerator.cpp)
   - UnitSquare() for structured 2D meshes
   - Initial support for quadrilateral elements

3. **Setup testing framework**
   - Integrate Google Test
   - Create first unit tests for Mesh class

4. **Implement basic utilities** (src/utils/)
   - Timer class for CPU/GPU timing
   - Logger class for structured output
   - CUDA error checking macros

### Known Issues & Blockers
- **Documentation placeholders**: ROADMAP.md, API_REFERENCE.md, USER_GUIDE.md are empty
- **Build system incomplete**: No CMakeLists.txt in subdirectories (src/, tests/, examples/)
- **Testing not configured**: Google Test not yet integrated in CMake

---

## ⚠️ Important Development Notes

### Critical Guidelines
- **NEVER ASSUME OR GUESS** - When in doubt, ask for clarification
- **Always verify file paths and imports** before use
- **Use project environment** (venv, node_modules, etc.) for all commands
- **Test your code** - No feature is complete without tests
- **Update documentation** when making architectural changes
- **Follow the planning workflow** - use `/plan-feature` before coding

### Session Management
- **Use `/clear`** when switching to completely different features
- **Use `/update-planning`** to save progress and decisions
- **Keep CLAUDE.md current** - update when patterns or practices change

### Quality Checklist
Before completing any feature:
- [ ] Code follows style guidelines
- [ ] Tests are written and passing
- [ ] Documentation is updated
- [ ] Error handling is implemented
- [ ] Performance impact is considered
- [ ] Security implications are reviewed

---

## 🔍 Search & Discovery Commands

When analyzing code or debugging:
1. **Use `tree` command** to understand project structure
2. **Search for patterns** using `grep` or `rg` (ripgrep)
3. **Check git history** for context on changes
4. **Review test files** to understand expected behavior
5. **Examine config files** for environment setup

---

*This document is automatically updated by `/prime` command and should be maintained as the project evolves.*

**Last updated: 2026-01-06 13:18 UTC**