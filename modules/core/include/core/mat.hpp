#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace mcv
{
    class Mat
    {
    public:
        Mat() = default;

        enum Depth
        {
            DEPTH_8U = 0,
            DEPTH_16U = 1,
            DEPTH_32F = 2
        };

        Mat(std::size_t rows, std::size_t cols, std::size_t channels = 1, Depth depth = DEPTH_8U);

        [[nodiscard]] std::size_t rows() const noexcept
        {
            return rows_;
        }

        [[nodiscard]] std::size_t cols() const noexcept
        {
            return cols_;
        }

        [[nodiscard]] std::size_t channels() const noexcept
        {
            return channels_;
        }

        [[nodiscard]] std::size_t size() const noexcept
        {
            return rows_ * cols_;
        }

        [[nodiscard]] bool empty() const noexcept
        {
            return pixels_.empty();
        }

        template <typename T>
        T at(std::size_t row, std::size_t col) const;
        template <typename T>
        void set(std::size_t row, std::size_t col, T value);

        void convertTo(Mat& dst, int rtype, double alpha = 1.0, double beta = 0.0) const;

        [[nodiscard]] Depth depth() const noexcept
        {
            return depth_;
        }

        [[nodiscard]] std::size_t elemSize() const noexcept;

        [[nodiscard]] const std::vector<std::uint8_t>& data() const noexcept
        {
            return pixels_;
        }

        [[nodiscard]] std::vector<std::uint8_t>& data() noexcept
        {
            return pixels_;
        }

        [[nodiscard]] std::size_t totalPixels() const noexcept
        {
            return rows_ * cols_;
        }

    private:
        [[nodiscard]] std::size_t offset(std::size_t row, std::size_t col) const;

        std::size_t rows_{0};
        std::size_t cols_{0};
        std::size_t channels_{1};
        Depth depth_{DEPTH_8U};
        std::vector<std::uint8_t> pixels_{};
    };
} // namespace mcv
