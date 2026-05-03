#include "imgproc/imgproc.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace mcv {
Histogram calcHist(const Mat& src)
{
    Histogram histogram{};
    for (const std::uint8_t pixel : src.data())
    {
        ++histogram[pixel];
    }
    return histogram;
}

void equalizeHist(const Mat& src, Mat& dst)
{
    if (src.empty())
    {
        throw std::invalid_argument("Cannot equalize an empty image");
    }

    const Histogram histogram = calcHist(src);

    std::array<std::size_t, 256> cdf{};
    cdf[0] = histogram[0];
    for (std::size_t i = 1; i < cdf.size(); ++i)
    {
        cdf[i] = cdf[i - 1] + histogram[i];
    }

    const auto firstNonZeroIt = std::ranges::find_if(histogram,
                                                     [](const std::size_t count) {
                                                         return count > 0;
                                                     });
    if (firstNonZeroIt == histogram.end())
    {
        throw std::invalid_argument("Image histogram has no valid pixels");
    }

    const std::size_t cdfMin = cdf[static_cast<std::size_t>(std::distance(
        histogram.begin(),
        firstNonZeroIt))];
    const std::size_t pixelCount = src.size();

    dst = Mat(src.rows(), src.cols());
    if (pixelCount == cdfMin)
    {
        dst.data() = src.data();
        return;
    }

    for (std::size_t i = 0; i < src.size(); ++i)
    {
        const std::uint8_t pixel = src.data()[i];
        const double normalized = static_cast<double>(cdf[pixel] - cdfMin) /
                                  static_cast<double>(pixelCount - cdfMin);
        const int mapped = static_cast<int>(std::lround(normalized * 255.0));
        dst.data()[i] = static_cast<std::uint8_t>(std::clamp(mapped, 0, 255));
    }
}
} // namespace mcv