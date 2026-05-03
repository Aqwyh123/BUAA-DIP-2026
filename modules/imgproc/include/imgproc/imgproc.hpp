#pragma once

#include "core/mat.hpp"

#include <array>
#include <cstddef>

namespace mcv {
using Histogram = std::array<std::size_t, 256>;

Histogram calcHist(const Mat& src);
void equalizeHist(const Mat& src, Mat& dst);
} // namespace mcv