#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace mcv {
class Mat
{
public:
    Mat() = default;
    Mat(std::size_t rows, std::size_t cols);

    [[nodiscard]] std::size_t rows() const noexcept
    {
        return rows_;
    }

    [[nodiscard]] std::size_t cols() const noexcept
    {
        return cols_;
    }

    [[nodiscard]] std::size_t size() const noexcept
    {
        return pixels_.size();
    }

    [[nodiscard]] bool empty() const noexcept
    {
        return pixels_.empty();
    }

    [[nodiscard]] std::uint8_t at(std::size_t row, std::size_t col) const;
    void set(std::size_t row, std::size_t col, std::uint8_t value);
    void convertTo(Mat& dst, int rtype, double alpha = 1.0, double beta = 0.0) const;

    [[nodiscard]] const std::vector<std::uint8_t>& data() const noexcept
    {
        return pixels_;
    }

    [[nodiscard]] std::vector<std::uint8_t>& data() noexcept
    {
        return pixels_;
    }

private:
    [[nodiscard]] std::size_t offset(std::size_t row, std::size_t col) const;

    std::size_t rows_{0};
    std::size_t cols_{0};
    std::vector<std::uint8_t> pixels_{};
};
} // namespace mcv