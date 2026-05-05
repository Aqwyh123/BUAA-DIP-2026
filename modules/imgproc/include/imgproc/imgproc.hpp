#pragma once

#include "core/mat.hpp"

#include <array>
#include <cstddef>

namespace mcv
{
    enum NormTypes
    {
        NORM_L2 = 4,
        NORM_MINMAX = 32
    };

    using Histogram = std::array<std::size_t, 256>;

    std::vector<Histogram> calcHist(const Mat& src);
    void equalizeHist(const Mat& src, Mat& dst);

    void normalize(const Mat& src,
                   Mat& dst,
                   double alpha = 1.0,
                   double beta = 0.0,
                   int normType = NORM_L2);

    void dft(const Mat& src, Mat& dst);
    void dct(const Mat& src, Mat& dst);
} // namespace mcv
