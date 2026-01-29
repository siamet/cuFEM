/**
 * @file Vector.hpp
 * @brief Dense vector operations for linear algebra
 *
 * Provides a simple vector class with common operations needed for
 * iterative solvers (dot product, norms, axpy, etc.)
 */

#pragma once

#include "Types.hpp"
#include <vector>
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <iostream>

namespace cuFEM {

/**
 * @brief Dense vector class for linear algebra operations
 */
class Vector {
public:
    /**
     * @brief Default constructor creates empty vector
     */
    Vector() : size_(0) {}

    /**
     * @brief Construct vector of given size
     *
     * @param size Vector size
     * @param init_value Initial value for all elements (default: 0.0)
     */
    explicit Vector(Index size, Real init_value = 0.0)
        : size_(size), data_(size, init_value) {}

    /**
     * @brief Construct from initializer list
     */
    Vector(std::initializer_list<Real> init)
        : size_(init.size()), data_(init) {}

    /**
     * @brief Construct from std::vector (move semantics)
     */
    explicit Vector(std::vector<Real>&& data)
        : size_(data.size()), data_(std::move(data)) {}

    /**
     * @brief Construct from std::vector (copy)
     */
    explicit Vector(const std::vector<Real>& data)
        : size_(data.size()), data_(data) {}

    // ========================================================================
    // Accessors
    // ========================================================================

    Index size() const { return size_; }

    const std::vector<Real>& data() const { return data_; }
    std::vector<Real>& data() { return data_; }

    Real operator[](Index i) const {
        return data_[i];
    }

    Real& operator[](Index i) {
        return data_[i];
    }

    Real at(Index i) const {
        if (i >= size_) {
            throw std::out_of_range("Vector index out of range");
        }
        return data_[i];
    }

    Real& at(Index i) {
        if (i >= size_) {
            throw std::out_of_range("Vector index out of range");
        }
        return data_[i];
    }

    // ========================================================================
    // Vector Operations
    // ========================================================================

    /**
     * @brief Dot product: result = this · other
     *
     * @param other Vector to dot with
     * @return Dot product value
     * @throws std::invalid_argument if sizes don't match
     */
    Real dot(const Vector& other) const {
        if (size_ != other.size_) {
            throw std::invalid_argument("Vector size mismatch in dot product");
        }

        Real result = 0.0;
        for (Index i = 0; i < size_; ++i) {
            result += data_[i] * other.data_[i];
        }
        return result;
    }

    /**
     * @brief Euclidean norm (L2 norm): ||x||₂
     */
    Real norm() const {
        return std::sqrt(dot(*this));
    }

    /**
     * @brief Squared norm: ||x||₂²
     */
    Real normSquared() const {
        return dot(*this);
    }

    /**
     * @brief Maximum absolute value: ||x||_∞
     */
    Real normInf() const {
        Real max_val = 0.0;
        for (const auto& val : data_) {
            max_val = std::max(max_val, std::abs(val));
        }
        return max_val;
    }

    /**
     * @brief Scale vector by scalar: this = alpha * this
     */
    void scale(Real alpha) {
        for (auto& val : data_) {
            val *= alpha;
        }
    }

    /**
     * @brief Zero out all elements
     */
    void zero() {
        std::fill(data_.begin(), data_.end(), 0.0);
    }

    /**
     * @brief Set all elements to a value
     */
    void fill(Real value) {
        std::fill(data_.begin(), data_.end(), value);
    }

    /**
     * @brief Vector addition: this = this + other
     *
     * @throws std::invalid_argument if sizes don't match
     */
    void add(const Vector& other) {
        if (size_ != other.size_) {
            throw std::invalid_argument("Vector size mismatch in addition");
        }
        for (Index i = 0; i < size_; ++i) {
            data_[i] += other.data_[i];
        }
    }

    /**
     * @brief Scaled vector addition: this = this + alpha * other
     *
     * @param alpha Scaling factor
     * @param other Vector to add
     * @throws std::invalid_argument if sizes don't match
     */
    void axpy(Real alpha, const Vector& other) {
        if (size_ != other.size_) {
            throw std::invalid_argument("Vector size mismatch in axpy");
        }
        for (Index i = 0; i < size_; ++i) {
            data_[i] += alpha * other.data_[i];
        }
    }

    /**
     * @brief Copy from another vector
     */
    void copy(const Vector& other) {
        if (size_ != other.size_) {
            size_ = other.size_;
            data_.resize(size_);
        }
        data_ = other.data_;
    }

    // ========================================================================
    // Operator Overloads
    // ========================================================================

    /**
     * @brief Vector addition: result = this + other
     */
    Vector operator+(const Vector& other) const {
        if (size_ != other.size_) {
            throw std::invalid_argument("Vector size mismatch in addition");
        }
        Vector result(size_);
        for (Index i = 0; i < size_; ++i) {
            result[i] = data_[i] + other.data_[i];
        }
        return result;
    }

    /**
     * @brief Vector subtraction: result = this - other
     */
    Vector operator-(const Vector& other) const {
        if (size_ != other.size_) {
            throw std::invalid_argument("Vector size mismatch in subtraction");
        }
        Vector result(size_);
        for (Index i = 0; i < size_; ++i) {
            result[i] = data_[i] - other.data_[i];
        }
        return result;
    }

    /**
     * @brief Scalar multiplication: result = alpha * this
     */
    Vector operator*(Real alpha) const {
        Vector result(size_);
        for (Index i = 0; i < size_; ++i) {
            result[i] = alpha * data_[i];
        }
        return result;
    }

    /**
     * @brief In-place addition
     */
    Vector& operator+=(const Vector& other) {
        add(other);
        return *this;
    }

    /**
     * @brief In-place subtraction
     */
    Vector& operator-=(const Vector& other) {
        if (size_ != other.size_) {
            throw std::invalid_argument("Vector size mismatch in subtraction");
        }
        for (Index i = 0; i < size_; ++i) {
            data_[i] -= other.data_[i];
        }
        return *this;
    }

    /**
     * @brief In-place scalar multiplication
     */
    Vector& operator*=(Real alpha) {
        scale(alpha);
        return *this;
    }

    // ========================================================================
    // Utility Functions
    // ========================================================================

    /**
     * @brief Print vector (for debugging)
     */
    void print() const {
        std::cout << "Vector(" << size_ << "): [";
        for (Index i = 0; i < std::min(size_, Index(10)); ++i) {
            std::cout << data_[i];
            if (i < size_ - 1) std::cout << ", ";
        }
        if (size_ > 10) {
            std::cout << ", ...";
        }
        std::cout << "]\n";
    }

    /**
     * @brief Resize vector
     *
     * @param new_size New size
     * @param init_value Initial value for new elements (if growing)
     */
    void resize(Index new_size, Real init_value = 0.0) {
        data_.resize(new_size, init_value);
        size_ = new_size;
    }

private:
    Index size_;               ///< Vector size
    std::vector<Real> data_;   ///< Vector data
};

/**
 * @brief Scalar-vector multiplication: result = alpha * v
 */
inline Vector operator*(Real alpha, const Vector& v) {
    return v * alpha;
}

} // namespace cuFEM
