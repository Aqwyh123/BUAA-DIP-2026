#pragma once

#include "core/mat.hpp"

namespace mcv {
enum NormTypes
{
    NORM_L2 = 4,
    NORM_MINMAX = 32
};

void normalize(const Mat& src,
               Mat& dst,
               double alpha = 1.0,
               double beta = 0.0,
               int normType = NORM_L2);
} // namespace mcv
