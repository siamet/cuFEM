/**
 * @file test_linalg.cpp
 * @brief Unit tests for linear algebra module (Vector and SparseMatrix)
 */

#include <gtest/gtest.h>
#include "cuFEM/Vector.hpp"
#include "cuFEM/SparseMatrix.hpp"
#include <cmath>

using namespace cuFEM;

// ============================================================================
// Vector Tests
// ============================================================================

TEST(Vector, DefaultConstructor) {
    Vector v;
    EXPECT_EQ(v.size(), 0);
}

TEST(Vector, SizeConstructor) {
    Vector v(5);
    EXPECT_EQ(v.size(), 5);
    for (Index i = 0; i < 5; ++i) {
        EXPECT_EQ(v[i], 0.0);
    }
}

TEST(Vector, SizeConstructorWithInitValue) {
    Vector v(5, 3.14);
    EXPECT_EQ(v.size(), 5);
    for (Index i = 0; i < 5; ++i) {
        EXPECT_NEAR(v[i], 3.14, 1e-12);
    }
}

TEST(Vector, StdVectorConstructor) {
    std::vector<Real> data = {1.0, 2.0, 3.0, 4.0, 5.0};
    Vector v(data);
    EXPECT_EQ(v.size(), 5);
    for (Index i = 0; i < 5; ++i) {
        EXPECT_EQ(v[i], data[i]);
    }
}

TEST(Vector, AccessOperators) {
    Vector v(5);
    for (Index i = 0; i < 5; ++i) {
        v[i] = static_cast<Real>(i + 1);
    }

    EXPECT_EQ(v[0], 1.0);
    EXPECT_EQ(v[4], 5.0);
}

TEST(Vector, AtMethod) {
    Vector v({1.0, 2.0, 3.0});
    EXPECT_EQ(v.at(0), 1.0);
    EXPECT_EQ(v.at(2), 3.0);
    EXPECT_THROW(v.at(3), std::out_of_range);
}

TEST(Vector, DotProduct) {
    Vector v1({1.0, 2.0, 3.0});
    Vector v2({4.0, 5.0, 6.0});

    Real dot = v1.dot(v2);
    // 1*4 + 2*5 + 3*6 = 4 + 10 + 18 = 32
    EXPECT_NEAR(dot, 32.0, 1e-12);
}

TEST(Vector, DotProductSelf) {
    Vector v({1.0, 2.0, 3.0});
    Real dot = v.dot(v);
    // 1^2 + 2^2 + 3^2 = 14
    EXPECT_NEAR(dot, 14.0, 1e-12);
}

TEST(Vector, Norm) {
    Vector v({3.0, 4.0});
    EXPECT_NEAR(v.norm(), 5.0, 1e-12);  // sqrt(9 + 16) = 5
}

TEST(Vector, NormSquared) {
    Vector v({3.0, 4.0});
    EXPECT_NEAR(v.normSquared(), 25.0, 1e-12);  // 9 + 16 = 25
}

TEST(Vector, NormInf) {
    Vector v({-5.0, 3.0, 2.0, -4.5});
    EXPECT_NEAR(v.normInf(), 5.0, 1e-12);
}

TEST(Vector, Scale) {
    Vector v({1.0, 2.0, 3.0});
    v.scale(2.0);

    EXPECT_NEAR(v[0], 2.0, 1e-12);
    EXPECT_NEAR(v[1], 4.0, 1e-12);
    EXPECT_NEAR(v[2], 6.0, 1e-12);
}

TEST(Vector, Zero) {
    Vector v({1.0, 2.0, 3.0});
    v.zero();

    for (Index i = 0; i < v.size(); ++i) {
        EXPECT_EQ(v[i], 0.0);
    }
}

TEST(Vector, Fill) {
    Vector v(5);
    v.fill(7.0);

    for (Index i = 0; i < v.size(); ++i) {
        EXPECT_NEAR(v[i], 7.0, 1e-12);
    }
}

TEST(Vector, Add) {
    Vector v1({1.0, 2.0, 3.0});
    Vector v2({4.0, 5.0, 6.0});
    v1.add(v2);

    EXPECT_NEAR(v1[0], 5.0, 1e-12);
    EXPECT_NEAR(v1[1], 7.0, 1e-12);
    EXPECT_NEAR(v1[2], 9.0, 1e-12);
}

TEST(Vector, Axpy) {
    Vector v1({1.0, 2.0, 3.0});
    Vector v2({4.0, 5.0, 6.0});
    v1.axpy(2.0, v2);  // v1 = v1 + 2*v2

    EXPECT_NEAR(v1[0], 9.0, 1e-12);   // 1 + 2*4 = 9
    EXPECT_NEAR(v1[1], 12.0, 1e-12);  // 2 + 2*5 = 12
    EXPECT_NEAR(v1[2], 15.0, 1e-12);  // 3 + 2*6 = 15
}

TEST(Vector, OperatorPlus) {
    Vector v1({1.0, 2.0, 3.0});
    Vector v2({4.0, 5.0, 6.0});
    Vector v3 = v1 + v2;

    EXPECT_NEAR(v3[0], 5.0, 1e-12);
    EXPECT_NEAR(v3[1], 7.0, 1e-12);
    EXPECT_NEAR(v3[2], 9.0, 1e-12);
}

TEST(Vector, OperatorMinus) {
    Vector v1({5.0, 7.0, 9.0});
    Vector v2({1.0, 2.0, 3.0});
    Vector v3 = v1 - v2;

    EXPECT_NEAR(v3[0], 4.0, 1e-12);
    EXPECT_NEAR(v3[1], 5.0, 1e-12);
    EXPECT_NEAR(v3[2], 6.0, 1e-12);
}

TEST(Vector, OperatorMultiply) {
    Vector v1({1.0, 2.0, 3.0});
    Vector v2 = v1 * 3.0;

    EXPECT_NEAR(v2[0], 3.0, 1e-12);
    EXPECT_NEAR(v2[1], 6.0, 1e-12);
    EXPECT_NEAR(v2[2], 9.0, 1e-12);

    // Test scalar-vector
    Vector v3 = 2.0 * v1;
    EXPECT_NEAR(v3[0], 2.0, 1e-12);
    EXPECT_NEAR(v3[1], 4.0, 1e-12);
    EXPECT_NEAR(v3[2], 6.0, 1e-12);
}

TEST(Vector, Copy) {
    Vector v1({1.0, 2.0, 3.0});
    Vector v2(5);
    v2.copy(v1);

    EXPECT_EQ(v2.size(), 3);
    for (Index i = 0; i < 3; ++i) {
        EXPECT_EQ(v2[i], v1[i]);
    }
}

TEST(Vector, Resize) {
    Vector v(3, 1.0);
    v.resize(5, 2.0);

    EXPECT_EQ(v.size(), 5);
    EXPECT_EQ(v[0], 1.0);
    EXPECT_EQ(v[2], 1.0);
    EXPECT_EQ(v[3], 2.0);
    EXPECT_EQ(v[4], 2.0);
}

// ============================================================================
// SparseMatrix Tests
// ============================================================================

TEST(SparseMatrix, DefaultConstructor) {
    SparseMatrix A;
    EXPECT_EQ(A.numRows(), 0);
    EXPECT_EQ(A.numCols(), 0);
    EXPECT_EQ(A.nnz(), 0);
}

TEST(SparseMatrix, SizeConstructor) {
    SparseMatrix A(5, 4);
    EXPECT_EQ(A.numRows(), 5);
    EXPECT_EQ(A.numCols(), 4);
    EXPECT_EQ(A.nnz(), 0);
}

TEST(SparseMatrix, CSRConstructor) {
    // 3×3 identity matrix
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 1.0, 1.0};

    SparseMatrix A(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    EXPECT_EQ(A.numRows(), 3);
    EXPECT_EQ(A.numCols(), 3);
    EXPECT_EQ(A.nnz(), 3);
}

TEST(SparseMatrix, AccessOperator) {
    // Create 3×3 matrix:
    // [1.0  0.0  2.0]
    // [0.0  3.0  0.0]
    // [4.0  0.0  5.0]
    std::vector<Index> row_ptr = {0, 2, 3, 5};
    std::vector<Index> col_indices = {0, 2, 1, 0, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0, 4.0, 5.0};

    SparseMatrix A(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    // Test stored values
    EXPECT_NEAR(A(0, 0), 1.0, 1e-12);
    EXPECT_NEAR(A(0, 2), 2.0, 1e-12);
    EXPECT_NEAR(A(1, 1), 3.0, 1e-12);
    EXPECT_NEAR(A(2, 0), 4.0, 1e-12);
    EXPECT_NEAR(A(2, 2), 5.0, 1e-12);

    // Test zero values
    EXPECT_NEAR(A(0, 1), 0.0, 1e-12);
    EXPECT_NEAR(A(1, 0), 0.0, 1e-12);
    EXPECT_NEAR(A(1, 2), 0.0, 1e-12);
    EXPECT_NEAR(A(2, 1), 0.0, 1e-12);
}

TEST(SparseMatrix, RowNnz) {
    std::vector<Index> row_ptr = {0, 2, 3, 5};
    std::vector<Index> col_indices = {0, 2, 1, 0, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0, 4.0, 5.0};

    SparseMatrix A(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    EXPECT_EQ(A.rowNnz(0), 2);
    EXPECT_EQ(A.rowNnz(1), 1);
    EXPECT_EQ(A.rowNnz(2), 2);
}

TEST(SparseMatrix, MultiplyIdentity) {
    // 3×3 identity matrix
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 1.0, 1.0};

    SparseMatrix I(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    Vector x({1.0, 2.0, 3.0});
    Vector y = I.multiply(x);

    EXPECT_EQ(y.size(), 3);
    EXPECT_NEAR(y[0], 1.0, 1e-12);
    EXPECT_NEAR(y[1], 2.0, 1e-12);
    EXPECT_NEAR(y[2], 3.0, 1e-12);
}

TEST(SparseMatrix, MultiplyGeneral) {
    // Matrix:
    // [1.0  0.0  2.0]
    // [0.0  3.0  0.0]
    // [4.0  0.0  5.0]
    std::vector<Index> row_ptr = {0, 2, 3, 5};
    std::vector<Index> col_indices = {0, 2, 1, 0, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0, 4.0, 5.0};

    SparseMatrix A(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    Vector x({1.0, 2.0, 3.0});
    Vector y = A.multiply(x);

    // y[0] = 1*1 + 2*3 = 7
    // y[1] = 3*2 = 6
    // y[2] = 4*1 + 5*3 = 19
    EXPECT_NEAR(y[0], 7.0, 1e-12);
    EXPECT_NEAR(y[1], 6.0, 1e-12);
    EXPECT_NEAR(y[2], 19.0, 1e-12);
}

TEST(SparseMatrix, Scale) {
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0};

    SparseMatrix A(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    A.scale(2.0);

    EXPECT_NEAR(A(0, 0), 2.0, 1e-12);
    EXPECT_NEAR(A(1, 1), 4.0, 1e-12);
    EXPECT_NEAR(A(2, 2), 6.0, 1e-12);
}

TEST(SparseMatrix, Zero) {
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0};

    SparseMatrix A(3, 3,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    A.zero();

    EXPECT_NEAR(A(0, 0), 0.0, 1e-12);
    EXPECT_NEAR(A(1, 1), 0.0, 1e-12);
    EXPECT_NEAR(A(2, 2), 0.0, 1e-12);
    EXPECT_EQ(A.nnz(), 3);  // Sparsity pattern preserved
}

TEST(SparseMatrix, Validation) {
    // Valid matrix should not throw
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0};

    EXPECT_NO_THROW(
        SparseMatrix A(3, 3,
                      std::move(row_ptr),
                      std::move(col_indices),
                      std::move(values))
    );
}

TEST(SparseMatrix, ValidationInvalidRowPtr) {
    // row_ptr has wrong size
    std::vector<Index> row_ptr = {0, 1, 2};  // Should be size 4
    std::vector<Index> col_indices = {0, 1, 2};
    std::vector<Real> values = {1.0, 2.0, 3.0};

    EXPECT_THROW(
        SparseMatrix A(3, 3,
                      std::move(row_ptr),
                      std::move(col_indices),
                      std::move(values)),
        std::runtime_error
    );
}

TEST(SparseMatrix, ValidationInvalidColIndex) {
    // Column index out of bounds
    std::vector<Index> row_ptr = {0, 1, 2, 3};
    std::vector<Index> col_indices = {0, 1, 5};  // 5 >= ncols (3)
    std::vector<Real> values = {1.0, 2.0, 3.0};

    EXPECT_THROW(
        SparseMatrix A(3, 3,
                      std::move(row_ptr),
                      std::move(col_indices),
                      std::move(values)),
        std::runtime_error
    );
}

TEST(SparseMatrix, Finalize) {
    // Create matrix with unsorted columns in rows
    std::vector<Index> row_ptr = {0, 2, 4};
    std::vector<Index> col_indices = {2, 0, 3, 1};  // Unsorted
    std::vector<Real> values = {2.0, 1.0, 4.0, 3.0};

    SparseMatrix A(2, 4,
                  std::move(row_ptr),
                  std::move(col_indices),
                  std::move(values));

    A.finalize();

    // After finalization, columns should be sorted within each row
    const auto& cols = A.colIndices();
    const auto& vals = A.values();

    // Row 0: should be sorted [0, 2]
    EXPECT_EQ(cols[0], 0);
    EXPECT_EQ(cols[1], 2);
    EXPECT_NEAR(vals[0], 1.0, 1e-12);
    EXPECT_NEAR(vals[1], 2.0, 1e-12);

    // Row 1: should be sorted [1, 3]
    EXPECT_EQ(cols[2], 1);
    EXPECT_EQ(cols[3], 3);
    EXPECT_NEAR(vals[2], 3.0, 1e-12);
    EXPECT_NEAR(vals[3], 4.0, 1e-12);
}
