#include "imgproc/imgproc.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace mcv
{
    std::vector<Histogram> calcHist(const Mat& src)
    {
        Mat working;
        if (src.depth() != Mat::DEPTH_8U)
        {
            working = Mat(src.rows(), src.cols(), src.channels(), Mat::DEPTH_8U);
            src.convertTo(working, -1, 1.0, 0.0);
        }
        else
        {
            working = src;
        }

        std::vector<Histogram> histograms(src.channels());
        const std::size_t pixelCount = src.size();
        for (std::size_t i = 0; i < pixelCount; ++i)
        {
            for (std::size_t c = 0; c < src.channels(); ++c)
            {
                ++histograms[c][working.data()[i * src.channels() + c]];
            }
        }
        return histograms;
    }

    void equalizeHist(const Mat& src, Mat& dst)
    {
        if (src.empty())
        {
            throw std::invalid_argument("Cannot equalize an empty image");
        }
        if (src.channels() != 1)
        {
            throw std::invalid_argument("equalizeHist is only supported for single-channel images");
        }

        const auto histograms = calcHist(src);
        const Histogram& histogram = histograms[0];

        std::array<std::size_t, 256> cdf{};
        cdf[0] = histogram[0];
        for (std::size_t i = 1; i < cdf.size(); ++i)
        {
            cdf[i] = cdf[i - 1] + histogram[i];
        }

        const auto firstNonZeroIt = std::ranges::find_if(histogram,
                                                         [](const std::size_t count)
                                                         {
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

        Mat working;
        if (src.depth() != Mat::DEPTH_8U)
        {
            working = Mat(src.rows(), src.cols(), src.channels(), Mat::DEPTH_8U);
            src.convertTo(working, -1, 1.0, 0.0);
        }
        else
        {
            working = src;
        }

        dst = Mat(src.rows(), src.cols(), src.channels(), Mat::DEPTH_8U);
        if (pixelCount == cdfMin)
        {
            if (src.depth() == Mat::DEPTH_8U)
            {
                dst.data() = src.data();
            }
            else
            {
                src.convertTo(dst, -1, 1.0, 0.0);
            }
            return;
        }

        for (std::size_t i = 0; i < dst.totalPixels(); ++i)
        {
            const std::uint8_t pixel = working.data()[i];
            const double normalized = static_cast<double>(cdf[pixel] - cdfMin) /
                static_cast<double>(pixelCount - cdfMin);
            const int mapped = static_cast<int>(std::lround(normalized * 255.0));
            dst.data()[i] = static_cast<std::uint8_t>(std::clamp(mapped, 0, 255));
        }
    }
} // namespace mcv
