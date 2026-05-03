#include "core/arithm.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <stdexcept>

namespace {
std::uint8_t saturateToByte(const double value)
{
    const int rounded = static_cast<int>(std::lround(value));
    return static_cast<std::uint8_t>(std::clamp(rounded, 0, 255));
}

void normalizeInternal(const mcv::Mat& src,
                       mcv::Mat& dst,
                       const std::uint8_t srcLow,
                       const std::uint8_t srcHigh,
                       const double alpha,
                       const double beta)
{
    if (srcLow >= srcHigh)
    {
        throw std::invalid_argument("srcLow must be less than srcHigh");
    }
    if (alpha > beta)
    {
        throw std::invalid_argument("alpha must be less than or equal to beta");
    }

    const double srcRange = srcHigh - srcLow;
    const double dstRange = beta - alpha;

    dst = mcv::Mat(src.rows(), src.cols());
    for (std::size_t i = 0; i < src.size(); ++i)
    {
        if (const std::uint8_t pixel = src.data()[i]; pixel <= srcLow)
        {
            dst.data()[i] = saturateToByte(alpha);
        }
        else if (pixel >= srcHigh)
        {
            dst.data()[i] = saturateToByte(beta);
        }
        else
        {
            const double t = static_cast<double>(pixel - srcLow) / srcRange;
            dst.data()[i] = saturateToByte(alpha + t * dstRange);
        }
    }
}
} // namespace

namespace mcv {
void normalize(const Mat& src, Mat& dst, const double alpha, const double beta, const int normType)
{
    if (src.empty())
    {
        throw std::invalid_argument("Cannot process an empty image");
    }
    if (normType != NORM_MINMAX)
    {
        throw std::invalid_argument("Only NORM_MINMAX is supported");
    }

    const auto [minIt, maxIt] = std::minmax_element(src.data().begin(), src.data().end());
    const std::uint8_t srcLow = *minIt;
    const std::uint8_t srcHigh = *maxIt;

    if (srcLow == srcHigh)
    {
        dst = Mat(src.rows(), src.cols());
        std::ranges::fill(dst.data(), saturateToByte(alpha));
        return;
    }


    normalizeInternal(src, dst, srcLow, srcHigh, alpha, beta);
}
} // namespace mcv
