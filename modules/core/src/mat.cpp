#include "core/mat.hpp"

#include <algorithm>
#include <cmath>

namespace mcv {
Mat::Mat(const std::size_t rows, const std::size_t cols) :
    rows_(rows), cols_(cols), pixels_(rows * cols, 0U)
{
    if (rows_ == 0 || cols_ == 0)
    {
        throw std::invalid_argument("Image dimensions must be positive");
    }
}

std::size_t Mat::offset(const std::size_t row, const std::size_t col) const
{
    if (row >= rows_ || col >= cols_)
    {
        throw std::out_of_range("Pixel index out of range");
    }
    return row * cols_ + col;
}

std::uint8_t Mat::at(const std::size_t row, const std::size_t col) const
{
    return pixels_.at(offset(row, col));
}

void Mat::set(const std::size_t row, const std::size_t col, const std::uint8_t value)
{
    pixels_.at(offset(row, col)) = value;
}

void Mat::convertTo(Mat& dst, const int rtype, const double alpha, const double beta) const
{
    if (empty())
    {
        throw std::invalid_argument("Cannot process an empty image");
    }
    if (rtype != -1)
    {
        throw std::invalid_argument("Only rtype=-1 is supported in this subset");
    }

    dst = Mat(rows_, cols_);
    for (std::size_t i = 0; i < size(); ++i)
    {
        const double scaled = alpha * static_cast<double>(pixels_[i]) + beta;
        const int rounded = static_cast<int>(std::lround(scaled));
        dst.data()[i] = static_cast<std::uint8_t>(std::clamp(rounded, 0, 255));
    }
}
} // namespace mcv