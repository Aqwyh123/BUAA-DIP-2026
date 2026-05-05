#include "core/mat.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <type_traits>

namespace mcv
{
    Mat::Mat(const std::size_t rows,
             const std::size_t cols,
             const std::size_t channels,
             const Depth depth) :
        rows_(rows), cols_(cols), channels_(channels), depth_(depth),
        pixels_(rows * cols * channels * static_cast<std::size_t>(depth == DEPTH_8U
                                                                      ? 1
                                                                      : depth == DEPTH_16U
                                                                      ? 2
                                                                      : 4),
                0U)
    {
    }

    std::size_t Mat::offset(const std::size_t row, const std::size_t col) const
    {
        if (row >= rows_ || col >= cols_)
        {
            throw std::out_of_range("Pixel index out of range");
        }
        return (row * cols_ + col) * channels_ * elemSize();
    }

    std::size_t Mat::elemSize() const noexcept
    {
        switch (depth_)
        {
        case DEPTH_8U: return 1;
        case DEPTH_16U: return 2;
        case DEPTH_32F: return 4;
        default: return 1;
        }
    }

    template <typename T>
    T Mat::at(const std::size_t row, const std::size_t col) const
    {
        const std::size_t off = offset(row, col);
        const std::uint8_t* ptr = pixels_.data() + off;
        if constexpr (std::is_same_v<T, std::uint8_t>)
        {
            return *ptr;
        }
        else if constexpr (std::is_same_v<T, std::uint16_t>)
        {
            return static_cast<std::uint16_t>(ptr[0]) | static_cast<std::uint16_t>(ptr[1]) << 8;
        }
        else if constexpr (std::is_same_v<T, float>)
        {
            float v;
            std::memcpy(&v, ptr, sizeof(float));
            return v;
        }
        else
        {
            static_assert(sizeof(T) == 0, "Unsupported type for Mat::at<T>");
            return T{};
        }
    }

    template <typename T>
    void Mat::set(const std::size_t row, const std::size_t col, T value)
    {
        const std::size_t off = offset(row, col);
        std::uint8_t* ptr = pixels_.data() + off;
        if constexpr (std::is_same_v<T, std::uint8_t>)
        {
            ptr[0] = value;
        }
        else if constexpr (std::is_same_v<T, std::uint16_t>)
        {
            ptr[0] = static_cast<std::uint8_t>(value & 0xFFU);
            ptr[1] = static_cast<std::uint8_t>(value >> 8 & 0xFFU);
        }
        else if constexpr (std::is_same_v<T, float>)
        {
            std::memcpy(ptr, &value, sizeof(float));
        }
        else
        {
            static_assert(sizeof(T) == 0, "Unsupported type for Mat::set<T>");
        }
    }

    template std::uint8_t Mat::at<std::uint8_t>(std::size_t, std::size_t) const;
    template std::uint16_t Mat::at<std::uint16_t>(std::size_t, std::size_t) const;
    template float Mat::at<float>(std::size_t, std::size_t) const;
    template void Mat::set<std::uint8_t>(std::size_t, std::size_t, std::uint8_t);
    template void Mat::set<std::uint16_t>(std::size_t, std::size_t, std::uint16_t);
    template void Mat::set<float>(std::size_t, std::size_t, float);

    void Mat::convertTo(Mat& dst, const int rtype, const double alpha, const double beta) const
    {
        if (empty())
        {
            throw std::invalid_argument("Cannot process an empty image");
        }

        Depth targetDepth = depth_;
        if (rtype == 0)
            targetDepth = DEPTH_8U;
        else if (rtype == 1)
            targetDepth = DEPTH_16U;
        else if (rtype == 2)
            targetDepth = DEPTH_32F;
        else if (rtype != -1)
            throw std::invalid_argument("Unsupported rtype for convertTo");

        if (dst.rows() != rows_ || dst.cols() != cols_ || dst.channels() != channels_ || dst.depth() != targetDepth)
        {
            dst = Mat(rows_, cols_, channels_, targetDepth);
        }

        auto srcToNorm = [&](const std::size_t pixelIndex, const std::size_t ch) -> double
        {
            const std::size_t byteOff = (pixelIndex * channels_ + ch) * elemSize();
            const std::uint8_t* ptr = pixels_.data() + byteOff;
            switch (depth_)
            {
            case DEPTH_8U: return ptr[0];
            case DEPTH_16U:
                {
                    const std::uint16_t v = static_cast<std::uint16_t>(ptr[0]) | static_cast<std::uint16_t>(ptr[1]) <<
                        8;
                    return v * 255.0 / 65535.0;
                }
            case DEPTH_32F:
                {
                    float f;
                    std::memcpy(&f, ptr, sizeof(float));
                    return static_cast<double>(f) * 255.0;
                }
            }
            return 0.0;
        };

        auto writeDstFromNorm = [&](Mat& m, const std::size_t pixelIndex, const std::size_t ch, const double normVal)
        {
            const std::size_t byteOff = (pixelIndex * m.channels() + ch) * m.elemSize();
            std::uint8_t* ptr = m.data().data() + byteOff;
            switch (m.depth())
            {
            case DEPTH_8U:
                {
                    const int rounded = static_cast<int>(std::lround(normVal));
                    ptr[0] = static_cast<std::uint8_t>(std::clamp(rounded, 0, 255));
                    break;
                }
            case DEPTH_16U:
                {
                    const int v = static_cast<int>(std::lround(normVal * 65535.0 / 255.0));
                    const std::uint16_t uv = static_cast<std::uint16_t>(std::clamp(v, 0, 65535));
                    ptr[0] = static_cast<std::uint8_t>(uv & 0xFFU);
                    ptr[1] = static_cast<std::uint8_t>(uv >> 8 & 0xFFU);
                    break;
                }
            case DEPTH_32F:
                {
                    const auto fv = static_cast<float>(normVal / 255.0);
                    std::memcpy(ptr, &fv, sizeof(float));
                    break;
                }
            }
        };

        const std::size_t pixels = rows_ * cols_;
        for (std::size_t p = 0; p < pixels; ++p)
        {
            for (std::size_t ch = 0; ch < channels_; ++ch)
            {
                const double srcNorm = srcToNorm(p, ch);
                const double scaled = alpha * srcNorm + beta;
                writeDstFromNorm(dst, p, ch, scaled);
            }
        }
    }
} // namespace mcv
