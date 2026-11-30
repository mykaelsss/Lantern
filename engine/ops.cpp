#include "ops.h"
#include <cstddef>
#include <format>
#include <span>
#include <stdexcept>

void ops::MatMul(std::span<const float> mat, std::span<const float> vec,
                 std::span<float> out) {
  if (mat.size() != vec.size() * out.size()) {
    throw std::invalid_argument(std::format(
        "matrix size does not match expected size: matrix has "
        "{} elements but expected {} ({} rows x {} cols)",
        mat.size(), vec.size() * out.size(), out.size(), vec.size()));
  }
  for (std::size_t i = 0; i < out.size(); ++i) {
    float sum = 0.0f;
    for (std::size_t j = 0; j < vec.size(); ++j) {
      float product = mat[vec.size() * i + j] * vec[j];
      sum += product;
    }
    out[i] = sum;
  }
}
