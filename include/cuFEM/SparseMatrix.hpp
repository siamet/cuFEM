/**
 * @file SparseMatrix.hpp
 * @brief Sparse matrix storage in CSR (Compressed Sparse Row) format
 *
 * CSR format stores a sparse matrix using three arrays:
 * - values: Non-zero entries
 * - col_indices: Column index for each non-zero
 * - row_ptr: Pointers to start of each row
 *
 * Memory efficient for sparse matrices (typical FEM systems < 1% density)
 */

#pragma once

#include "Types.hpp"
#include "Vector.hpp"
#include <vector>
#include <stdexcept>
#include <algorithm>

namespace cuFEM {

/**
 * @brief Sparse matrix in CSR (Compressed Sparse Row) format
 *
 * Example 3×3 matrix:
 *   [1.0  0.0  2.0]
 *   [0.0  3.0  0.0]
 *   [4.0  0.0  5.0]
 *
 * CSR representation:
 *   values      = [1.0, 2.0, 3.0, 4.0, 5.0]
 *   col_indices = [0,   2,   1,   0,   2  ]
 *   row_ptr     = [0,   2,   3,   5      ]
 */
class SparseMatrix {
public:
    /**
     * @brief Default constructor creates empty matrix
     */
    SparseMatrix() : nrows_(0), ncols_(0), nnz_(0) {}

    /**
     * @brief Construct sparse matrix with given dimensions
     *
     * @param nrows Number of rows
     * @param ncols Number of columns
     */
    SparseMatrix(Index nrows, Index ncols)
        : nrows_(nrows), ncols_(ncols), nnz_(0) {
        row_ptr_.resize(nrows + 1, 0);
    }

    /**
     * @brief Construct from CSR arrays (move semantics)
     *
     * @param nrows Number of rows
     * @param ncols Number of columns
     * @param row_ptr Row pointer array (size: nrows+1)
     * @param col_indices Column index array (size: nnz)
     * @param values Value array (size: nnz)
     */
    SparseMatrix(Index nrows, Index ncols,
                std::vector<Index>&& row_ptr,
                std::vector<Index>&& col_indices,
                std::vector<Real>&& values)
        : nrows_(nrows), ncols_(ncols),
          row_ptr_(std::move(row_ptr)),
          col_indices_(std::move(col_indices)),
          values_(std::move(values)) {
        nnz_ = values_.size();
        validate();
    }

    // ========================================================================
    // Accessors
    // ========================================================================

    Index numRows() const { return nrows_; }
    Index numCols() const { return ncols_; }
    Index nnz() const { return nnz_; }

    const std::vector<Index>& rowPtr() const { return row_ptr_; }
    const std::vector<Index>& colIndices() const { return col_indices_; }
    const std::vector<Real>& values() const { return values_; }

    std::vector<Index>& rowPtr() { return row_ptr_; }
    std::vector<Index>& colIndices() { return col_indices_; }
    std::vector<Real>& values() { return values_; }

    /**
     * @brief Get value at (i, j)
     *
     * @param i Row index
     * @param j Column index
     * @return Value at (i, j), or 0.0 if not stored
     * @throws std::out_of_range if indices are invalid
     */
    Real operator()(Index i, Index j) const {
        if (i >= nrows_ || j >= ncols_) {
            throw std::out_of_range("Matrix index out of range");
        }

        // Search for column j in row i
        Index row_start = row_ptr_[i];
        Index row_end = row_ptr_[i + 1];

        for (Index k = row_start; k < row_end; ++k) {
            if (col_indices_[k] == j) {
                return values_[k];
            }
        }

        return 0.0;  // Not stored, return zero
    }

    /**
     * @brief Get number of non-zeros in row i
     */
    Index rowNnz(Index i) const {
        if (i >= nrows_) {
            throw std::out_of_range("Row index out of range");
        }
        return row_ptr_[i + 1] - row_ptr_[i];
    }

    // ========================================================================
    // Matrix Operations
    // ========================================================================

    /**
     * @brief Sparse matrix-vector multiplication: y = A*x
     *
     * @param x Input vector (size: ncols)
     * @return Result vector y = A*x (size: nrows)
     * @throws std::invalid_argument if dimensions don't match
     */
    Vector multiply(const Vector& x) const {
        if (x.size() != ncols_) {
            throw std::invalid_argument(
                "Matrix-vector dimension mismatch: A is " +
                std::to_string(nrows_) + "x" + std::to_string(ncols_) +
                ", x is " + std::to_string(x.size()));
        }

        Vector y(nrows_, 0.0);

        for (Index i = 0; i < nrows_; ++i) {
            Real sum = 0.0;
            for (Index k = row_ptr_[i]; k < row_ptr_[i + 1]; ++k) {
                sum += values_[k] * x[col_indices_[k]];
            }
            y[i] = sum;
        }

        return y;
    }

    /**
     * @brief Scale matrix by scalar: A = alpha * A
     */
    void scale(Real alpha) {
        for (auto& val : values_) {
            val *= alpha;
        }
    }

    /**
     * @brief Zero out all values (keep sparsity pattern)
     */
    void zero() {
        std::fill(values_.begin(), values_.end(), 0.0);
    }

    // ========================================================================
    // Matrix Assembly
    // ========================================================================

    /**
     * @brief Reserve space for matrix assembly
     *
     * @param estimated_nnz Estimated number of non-zeros
     */
    void reserve(Index estimated_nnz) {
        col_indices_.reserve(estimated_nnz);
        values_.reserve(estimated_nnz);
    }

    /**
     * @brief Set value at (i, j) - for assembly
     *
     * Note: This is inefficient for repeated calls. Use for initial setup only.
     *
     * @param i Row index
     * @param j Column index
     * @param value Value to set
     */
    void set(Index i, Index j, Real value) {
        if (i >= nrows_ || j >= ncols_) {
            throw std::out_of_range("Matrix index out of range");
        }

        Index row_start = row_ptr_[i];
        Index row_end = row_ptr_[i + 1];

        // Search for existing entry
        for (Index k = row_start; k < row_end; ++k) {
            if (col_indices_[k] == j) {
                values_[k] = value;
                return;
            }
        }

        // If not found, need to insert (expensive operation)
        throw std::runtime_error(
            "SparseMatrix::set() called on non-existent entry. "
            "Use proper assembly for matrix construction.");
    }

    /**
     * @brief Add value to (i, j) - for assembly
     *
     * @param i Row index
     * @param j Column index
     * @param value Value to add
     */
    void add(Index i, Index j, Real value) {
        if (std::abs(value) < 1e-15) return;  // Skip near-zero values

        if (i >= nrows_ || j >= ncols_) {
            throw std::out_of_range("Matrix index out of range");
        }

        Index row_start = row_ptr_[i];
        Index row_end = row_ptr_[i + 1];

        // Search for existing entry
        for (Index k = row_start; k < row_end; ++k) {
            if (col_indices_[k] == j) {
                values_[k] += value;
                return;
            }
        }

        // Not found - would need insertion (not implemented efficiently here)
        throw std::runtime_error(
            "SparseMatrix::add() called on non-existent entry. "
            "Use proper assembly for matrix construction.");
    }

    /**
     * @brief Finalize matrix after assembly
     *
     * Sorts column indices within each row and updates nnz count
     */
    void finalize() {
        nnz_ = values_.size();

        // Sort each row by column index
        for (Index i = 0; i < nrows_; ++i) {
            Index row_start = row_ptr_[i];
            Index row_end = row_ptr_[i + 1];

            // Create pairs of (col_index, value)
            std::vector<std::pair<Index, Real>> row_data;
            for (Index k = row_start; k < row_end; ++k) {
                row_data.emplace_back(col_indices_[k], values_[k]);
            }

            // Sort by column index
            std::sort(row_data.begin(), row_data.end());

            // Write back
            for (size_t k = 0; k < row_data.size(); ++k) {
                col_indices_[row_start + k] = row_data[k].first;
                values_[row_start + k] = row_data[k].second;
            }
        }

        validate();
    }

    // ========================================================================
    // Utility Functions
    // ========================================================================

    /**
     * @brief Validate CSR data structure integrity
     *
     * @throws std::runtime_error if validation fails
     */
    void validate() const {
        // Check row_ptr size
        if (row_ptr_.size() != static_cast<size_t>(nrows_ + 1)) {
            throw std::runtime_error("Invalid row_ptr size");
        }

        // Check row_ptr is monotonically increasing
        for (Index i = 0; i < nrows_; ++i) {
            if (row_ptr_[i] > row_ptr_[i + 1]) {
                throw std::runtime_error("row_ptr not monotonically increasing");
            }
        }

        // Check sizes match
        if (row_ptr_[nrows_] != static_cast<Index>(values_.size())) {
            throw std::runtime_error("row_ptr and values size mismatch");
        }

        if (values_.size() != col_indices_.size()) {
            throw std::runtime_error("values and col_indices size mismatch");
        }

        // Check column indices are valid
        for (Index col : col_indices_) {
            if (col >= ncols_) {
                throw std::runtime_error("Invalid column index: " + std::to_string(col));
            }
        }
    }

    /**
     * @brief Print matrix (for debugging)
     *
     * @param dense If true, print as dense matrix. Otherwise, print CSR format.
     */
    void print(bool dense = false) const {
        if (dense) {
            for (Index i = 0; i < nrows_; ++i) {
                for (Index j = 0; j < ncols_; ++j) {
                    std::cout << (*this)(i, j) << " ";
                }
                std::cout << "\n";
            }
        } else {
            std::cout << "SparseMatrix " << nrows_ << "x" << ncols_
                     << " with " << nnz_ << " non-zeros\n";
            std::cout << "row_ptr: ";
            for (auto v : row_ptr_) std::cout << v << " ";
            std::cout << "\ncol_indices: ";
            for (auto v : col_indices_) std::cout << v << " ";
            std::cout << "\nvalues: ";
            for (auto v : values_) std::cout << v << " ";
            std::cout << "\n";
        }
    }

private:
    Index nrows_;                      ///< Number of rows
    Index ncols_;                      ///< Number of columns
    Index nnz_;                        ///< Number of non-zeros
    std::vector<Index> row_ptr_;       ///< Row pointers (size: nrows+1)
    std::vector<Index> col_indices_;   ///< Column indices (size: nnz)
    std::vector<Real> values_;         ///< Non-zero values (size: nnz)
};

} // namespace cuFEM
