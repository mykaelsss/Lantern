#pragma once
#include <span>

namespace ops {
// Matrix-vector multiply: out = mat * vec.
// `mat` is an (out.size(), vec.size()) matrix flattened in row-major order,
// so out[i] is the dot product of row i with `vec`.
// Throws std::invalid_argument if mat.size() != vec.size() * out.size().
void MatMul(std::span<const float> mat, std::span<const float> vec,
            std::span<float> out);
} // namespace ops
