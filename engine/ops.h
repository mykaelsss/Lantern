#pragma once
#include <span>

namespace ops {
void MatMul(std::span<const float> mat, std::span<const float> vec,
            std::span<float> out);
} // namespace ops
