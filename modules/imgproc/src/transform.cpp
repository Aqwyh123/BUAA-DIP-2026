#include "imgproc/imgproc.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <ranges>
#include <stdexcept>
#include <vector>

namespace
{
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

        dst = mcv::Mat(src.rows(), src.cols(), src.channels());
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

    constexpr double kPi = std::numbers::pi;

    using Complex = std::complex<double>;

    [[nodiscard]] constexpr std::size_t nextPow2(const std::size_t n) noexcept
    {
        if (n == 0)
            return 1;
        std::size_t p = 1;
        while (p < n)
            p <<= 1;
        return p;
    }

    void fft(std::vector<Complex>& data)
    {
        const std::size_t N = data.size();
        if (N <= 1)
            return;

        for (std::size_t i = 1, j = 0; i < N; ++i)
        {
            std::size_t bit = N >> 1;
            for (; j & bit; bit >>= 1)
                j ^= bit;
            j ^= bit;
            if (i < j)
                std::swap(data[i], data[j]);
        }

        for (std::size_t len = 2; len <= N; len <<= 1)
        {
            const double angle = -2.0 * kPi / static_cast<double>(len);
            const Complex wlen(std::cos(angle), std::sin(angle));
            for (std::size_t i = 0; i < N; i += len)
            {
                Complex w(1.0, 0.0);
                for (std::size_t j = 0; j < len / 2; ++j)
                {
                    const Complex u = data[i + j];
                    const Complex v = data[i + j + len / 2] * w;
                    data[i + j] = u + v;
                    data[i + j + len / 2] = u - v;
                    w *= wlen;
                }
            }
        }
    }

    [[nodiscard]] double samplePixel(const mcv::Mat& src, const std::size_t r, const std::size_t c)
    {
        const std::size_t idx = r * src.cols() + c;
        switch (src.depth())
        {
        case mcv::Mat::DEPTH_8U: return src.data()[idx];
        case mcv::Mat::DEPTH_16U: return
                static_cast<double>(src.at<std::uint16_t>(r, c)) * 255.0 / 65535.0;
        case mcv::Mat::DEPTH_32F: return static_cast<double>(src.at<float>(r, c)) * 255.0;
        default: return src.data()[idx];
        }
    }

    [[nodiscard]] std::vector<Complex> fft2D(const mcv::Mat& src)
    {
        const std::size_t rows = src.rows();
        const std::size_t cols = src.cols();
        const std::size_t fftCols = nextPow2(cols);
        const std::size_t fftRows = nextPow2(rows);

        std::vector<Complex> data(fftRows * fftCols);
        for (std::size_t r = 0; r < rows; ++r)
        {
            std::vector<Complex> row(fftCols);
            for (std::size_t c = 0; c < cols; ++c)
                row[c] = Complex(samplePixel(src, r, c), 0.0);
            fft(row);
            for (std::size_t c = 0; c < fftCols; ++c)
                data[r * fftCols + c] = row[c];
        }

        for (std::size_t c = 0; c < fftCols; ++c)
        {
            std::vector<Complex> col(fftRows);
            for (std::size_t r = 0; r < fftRows; ++r)
                col[r] = data[r * fftCols + c];
            fft(col);
            for (std::size_t r = 0; r < fftRows; ++r)
                data[r * fftCols + c] = col[r];
        }

        return data;
    }

    [[nodiscard]] std::vector<double> dct2D(const mcv::Mat& src)
    {
        const std::size_t rows = src.rows();
        const std::size_t cols = src.cols();
        const std::size_t N_rows = nextPow2(rows * 2);
        const std::size_t N_cols = nextPow2(cols * 2);

        std::vector<Complex> rowDct(rows * N_cols);
        for (std::size_t r = 0; r < rows; ++r)
        {
            std::vector y(N_cols, Complex(0.0, 0.0));
            for (std::size_t c = 0; c < cols; ++c)
            {
                const double x = samplePixel(src, r, c);
                y[c] = Complex(x, 0.0);
                y[N_cols - 1 - c] = Complex(x, 0.0);
            }
            fft(y);
            for (std::size_t k = 0; k < cols; ++k)
            {
                const double angle = -kPi * static_cast<double>(k) / (2.0 * static_cast<double>(cols));
                const Complex twiddle(std::cos(angle), std::sin(angle));
                const Complex v = y[k] * twiddle;
                double coeff = 2.0 * v.real();
                if (k == 0)
                    coeff *= std::sqrt(1.0 / static_cast<double>(cols));
                else
                    coeff *= std::sqrt(2.0 / static_cast<double>(cols));
                rowDct[r * N_cols + k] = Complex(coeff, 0.0);
            }
        }

        std::vector result(rows * cols, 0.0);
        for (std::size_t c = 0; c < cols; ++c)
        {
            std::vector y(N_rows, Complex(0.0, 0.0));
            for (std::size_t r = 0; r < rows; ++r)
            {
                const double x = rowDct[r * N_cols + c].real();
                y[r] = Complex(x, 0.0);
                y[N_rows - 1 - r] = Complex(x, 0.0);
            }
            fft(y);
            for (std::size_t k = 0; k < rows; ++k)
            {
                const double angle = -kPi * static_cast<double>(k) / (2.0 * static_cast<double>(rows));
                const Complex twiddle(std::cos(angle), std::sin(angle));
                const Complex v = y[k] * twiddle;
                double coeff = 2.0 * v.real();
                if (k == 0)
                    coeff *= std::sqrt(1.0 / static_cast<double>(rows));
                else
                    coeff *= std::sqrt(2.0 / static_cast<double>(rows));
                result[k * cols + c] = coeff;
            }
        }

        return result;
    }
} // namespace

namespace mcv
{
    void dft(const Mat& src, Mat& dst)
    {
        if (src.empty())
            throw std::invalid_argument("Cannot transform an empty image");
        if (src.channels() != 1)
            throw std::invalid_argument("dft is only supported for single-channel images");

        const std::size_t rows = src.rows();
        const std::size_t cols = src.cols();

        const auto spectrum = fft2D(src);
        const std::size_t fftCols = nextPow2(cols);

        dst = Mat(rows, cols, 2, Mat::DEPTH_32F);
        for (std::size_t r = 0; r < rows; ++r)
        {
            for (std::size_t c = 0; c < cols; ++c)
            {
                const Complex v = spectrum[r * fftCols + c];
                const std::size_t base = (r * cols + c) * 2 * sizeof(float);
                auto re = static_cast<float>(v.real());
                auto im = static_cast<float>(v.imag());
                std::memcpy(&dst.data()[base], &re, sizeof(float));
                std::memcpy(&dst.data()[base + sizeof(float)], &im, sizeof(float));
            }
        }
    }

    void dct(const Mat& src, Mat& dst)
    {
        if (src.empty())
            throw std::invalid_argument("Cannot transform an empty image");
        if (src.channels() != 1)
            throw std::invalid_argument("dct is only supported for single-channel images");

        const std::size_t rows = src.rows();
        const std::size_t cols = src.cols();

        const auto coefficients = dct2D(src);

        dst = Mat(rows, cols, 1, Mat::DEPTH_32F);
        for (std::size_t i = 0; i < coefficients.size(); ++i)
        {
            const auto v = static_cast<float>(coefficients[i]);
            std::memcpy(&dst.data()[i * sizeof(float)], &v, sizeof(float));
        }
    }

    void normalize(const Mat& src, Mat& dst, const double alpha, const double beta, const int normType)
    {
        if (src.empty())
        {
            throw std::invalid_argument("Cannot process an empty image");
        }

        if (normType == NORM_L2)
        {
            double norm = 0.0;
            for (std::size_t i = 0; i < src.totalPixels(); ++i)
            {
                for (std::size_t c = 0; c < src.channels(); ++c)
                {
                    double v = 0.0;
                    const std::size_t byteOff = (i * src.channels() + c) * src.elemSize();
                    const std::uint8_t* ptr = src.data().data() + byteOff;
                    switch (src.depth())
                    {
                    case Mat::DEPTH_8U: v = static_cast<double>(ptr[0]);
                        break;
                    case Mat::DEPTH_16U
                    : v = static_cast<double>(
                            static_cast<std::uint16_t>(ptr[0]) | static_cast<std::uint16_t>(ptr[
                                1]) << 8) / 256.0;
                        break;
                    case Mat::DEPTH_32F:
                        {
                            float f;
                            std::memcpy(&f, ptr, sizeof(float));
                            v = static_cast<double>(f);
                            break;
                        }
                    }
                    norm += v * v;
                }
            }
            norm = std::sqrt(norm);
            if (norm < 1e-12)
            {
                dst = src;
                return;
            }

            dst = Mat(src.rows(), src.cols(), src.channels(), src.depth());
            const double scale = alpha / norm;
            for (std::size_t i = 0; i < src.totalPixels(); ++i)
            {
                for (std::size_t c = 0; c < src.channels(); ++c)
                {
                    double v = 0.0;
                    const std::size_t srcOff = (i * src.channels() + c) * src.elemSize();
                    const std::size_t dstOff = (i * src.channels() + c) * dst.elemSize();
                    const std::uint8_t* srcPtr = src.data().data() + srcOff;
                    std::uint8_t* dstPtr = dst.data().data() + dstOff;
                    switch (src.depth())
                    {
                    case Mat::DEPTH_8U: v = static_cast<double>(srcPtr[0]) * scale;
                        dstPtr[0] = static_cast<std::uint8_t>(std::clamp(
                            static_cast<int>(std::lround(v)),
                            0,
                            255));
                        break;
                    case Mat::DEPTH_16U:
                        {
                            const std::uint16_t sv =
                                static_cast<std::uint16_t>(srcPtr[0]) | static_cast<std::uint16_t>(
                                    srcPtr[1]) << 8;
                            v = static_cast<double>(sv) * scale;
                            const auto dv = static_cast<std::uint16_t>(std::clamp(
                                static_cast<int>(std::lround(v)),
                                0,
                                65535));
                            dstPtr[0] = static_cast<std::uint8_t>(dv & 0xFFU);
                            dstPtr[1] = static_cast<std::uint8_t>(dv >> 8 & 0xFFU);
                        }
                        break;
                    case Mat::DEPTH_32F:
                        {
                            float f;
                            std::memcpy(&f, srcPtr, sizeof(float));
                            f = static_cast<float>(static_cast<double>(f) * scale);
                            std::memcpy(dstPtr, &f, sizeof(float));
                        }
                        break;
                    }
                }
            }
            return;
        }

        if (normType != NORM_MINMAX)
        {
            throw std::invalid_argument("Unsupported normalization type");
        }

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

        const auto [minIt, maxIt] = std::minmax_element(working.data().begin(), working.data().end());
        const std::uint8_t srcLow = *minIt;
        const std::uint8_t srcHigh = *maxIt;

        if (srcLow == srcHigh)
        {
            dst = Mat(src.rows(), src.cols(), src.channels(), Mat::DEPTH_8U);
            std::ranges::fill(dst.data(), saturateToByte(alpha));
            return;
        }

        normalizeInternal(working, dst, srcLow, srcHigh, alpha, beta);
    }
} // namespace mcv

