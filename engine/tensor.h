#pragma once
#include "model-load-error.h"
#include <cstddef>
#include <istream>
#include <span>
#include <stdexcept>
#include <vector>

// A 2D grid of T (rows x cols) stored in one flat std::vector in row-major
// order: row 0's elements first, then row 1's, and so on.
template <class T> class Tensor {
public:
  // Element at (row, col). Throws std::out_of_range if either is too big.
  T &At(std::size_t row, std::size_t col) {
    InRange(row, col);
    std::size_t idx = ComputeIdx(row, col);
    return vector_[idx];
  }
  const T &At(std::size_t row, std::size_t col) const {
    InRange(row, col);
    std::size_t idx = ComputeIdx(row, col);
    return vector_[idx];
  }
  // Total number of elements (rows * cols).
  std::size_t Size() const { return rows_ * cols_; }
  // Overwrites every element with raw bytes read straight from `stream`, so
  // the bytes must already be in T's in-memory format (little-endian floats
  // for model files). Throws ModelLoadError on a short read.
  void Fill(std::istream &stream) {
    auto size = vector_.size() * sizeof(T);
    stream.read(reinterpret_cast<char *>(vector_.data()), size);
    if (!stream) {
      throw ModelLoadError("unexpected end of stream while reading tensor");
    }
  }
  // A read-only view of row `row` (cols elements), without copying.
  // Rows are contiguous in row-major order, so the view starts at (row, 0).
  std::span<const T> GetRow(const std::size_t row) const {
    return std::span<const T>{&At(row, 0), cols_};
  }
  std::size_t GetRows() const { return rows_; }
  std::size_t GetCols() const { return cols_; }
  // An empty (0, 0) tensor.
  Tensor() : rows_(0), cols_(0), vector_(0, 0) {}
  // A (rows, cols) tensor with every element set to 0.
  Tensor(std::size_t rows, std::size_t cols)
      : rows_(rows), cols_(cols), vector_(rows * cols, 0) {}

private:
  // Position of (row, col) in vector_.
  std::size_t ComputeIdx(std::size_t row, std::size_t col) const {
    return (cols_ * row) + col;
  }
  // Throws std::out_of_range if (row, col) is outside the tensor.
  void InRange(std::size_t row, std::size_t col) const {
    if (col >= cols_) {
      throw std::out_of_range("Column out of bounds");
    }
    if (row >= rows_) {
      throw std::out_of_range("Row out of bounds");
    }
  }
  std::size_t rows_;
  std::size_t cols_;
  std::vector<T> vector_;
};
