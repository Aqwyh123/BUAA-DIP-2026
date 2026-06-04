#include "core/mat.hpp"
#include "imgcodecs/imgcodecs.hpp"
#include "imgproc/imgproc.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <exception>
#include <iostream>
#include <ranges>
#include <string>
#include <vector>

namespace {
mcv::Mat dftToVisual(const mcv::Mat& complexSpectrum)
{
    const std::size_t rows = complexSpectrum.rows();
    const std::size_t cols = complexSpectrum.cols();

    std::vector<double> magnitude(rows * cols);
    for (std::size_t r = 0; r < rows; ++r)
        for (std::size_t c = 0; c < cols; ++c)
        {
            float re, im;
            const std::size_t base = (r * cols + c) * 2 * sizeof(float);
            std::memcpy(&re, &complexSpectrum.data()[base], sizeof(float));
            std::memcpy(&im, &complexSpectrum.data()[base + sizeof(float)], sizeof(float));
            magnitude[r * cols + c] = std::log1p(std::sqrt(re * re + im * im));
        }

    std::vector<double> shifted(rows * cols);
    const std::size_t rHalf = rows / 2;
    const std::size_t cHalf = cols / 2;
    for (std::size_t r = 0; r < rows; ++r)
        for (std::size_t c = 0; c < cols; ++c)
            shifted[(r + rHalf) % rows * cols + (c + cHalf) % cols] = magnitude[r * cols + c];

    auto sorted = shifted;
    const std::size_t n = sorted.size();
    std::ranges::sort(sorted);
    const std::size_t loIdx = n / 200;
    const std::size_t hiIdx = n - 1 - n / 200;
    const double loVal = sorted[loIdx];
    const double hiVal = sorted[hiIdx];
    const double range = hiVal - loVal;

    mcv::Mat dst(rows, cols);
    if (range < 1e-12)
        return dst;

    for (std::size_t i = 0; i < n; ++i)
    {
        const double clamped = std::clamp(shifted[i], loVal, hiVal);
        const double norm = (clamped - loVal) / range;
        const double gamma = std::pow(norm, 1.0 / 2.2);
        dst.data()[i] = static_cast<std::uint8_t>(std::clamp(
            static_cast<int>(std::lround(gamma * 255.0)),
            0,
            255));
    }
    return dst;
}

mcv::Mat dctToVisual(const mcv::Mat& coefficients)
{
    const std::size_t rows = coefficients.rows();
    const std::size_t cols = coefficients.cols();

    std::vector<double> values(rows * cols);
    for (std::size_t r = 0; r < rows; ++r)
        for (std::size_t c = 0; c < cols; ++c)
            values[r * cols + c] = std::log1p(
                std::abs(static_cast<double>(coefficients.at<float>(r, c))));

    auto sorted = values;
    const std::size_t n = sorted.size();
    std::ranges::sort(sorted);
    const std::size_t loIdx = n / 200;
    const std::size_t hiIdx = n - 1 - n / 200;
    const double loVal = sorted[loIdx];
    const double hiVal = sorted[hiIdx];
    const double range = hiVal - loVal;

    mcv::Mat dst(rows, cols);
    if (range < 1e-12)
        return dst;

    for (std::size_t i = 0; i < n; ++i)
    {
        const double clamped = std::clamp(values[i], loVal, hiVal);
        const double norm = (clamped - loVal) / range;
        const double gamma = std::pow(norm, 1.0 / 2.2);
        dst.data()[i] = static_cast<std::uint8_t>(std::clamp(
            static_cast<int>(std::lround(gamma * 255.0)),
            0,
            255));
    }
    return dst;
}

void printUsage()
{
    std::cout
        << "Usage:\n"
        << "  mcv open <input.{bmp|pbm|pgm|ppm|pnm}>\n"
        << "  mcv equalize <input> <output.{bmp|pbm|pgm|ppm|pnm}>\n"
        << "  mcv dft|fourier <input> <output.{bmp|pbm|pgm|ppm|pnm}>\n"
        << "  mcv dct|cosine <input> <output.{bmp|pbm|pgm|ppm|pnm}>\n"
        << "  mcv linear <input> <output.{bmp|pbm|pgm|ppm|pnm}> <alpha> <beta>\n"
        << "  mcv stretch <input> <output.{bmp|pbm|pgm|ppm|pnm}> [outLow outHigh]\n"
        << "  mcv compress <input> <output.{jpg|jpeg}> [quality]\n";
}

int parseInt(const char* text)
{
    return std::stoi(std::string(text));
}

double parseDouble(const char* text)
{
    return std::stod(std::string(text));
}
} // namespace

int main(const int argc, char* argv[])
{
    try
    {
        if (argc < 3)
        {
            printUsage();
            return 1;
        }

        const std::string cmd = argv[1];
        const std::string inputPath = argv[2];

        const auto image = mcv::imread(inputPath, mcv::IMREAD_GRAYSCALE);
        if (image.empty())
        {
            std::cerr << "Error: Failed to load image: " << inputPath << '\n';
            return 2;
        }

        if (cmd == "open")
        {
            std::cout << "Opened image: " << inputPath << "\n"
                << "  rows: " << image.rows() << "\n"
                << "  cols: " << image.cols() << "\n"
                << "  channels: " << image.channels() << "\n"
                << "  pixels: " << image.size() << "\n";
            return 0;
        }

        if (cmd == "equalize")
        {
            if (argc != 4)
            {
                printUsage();
                return 1;
            }
            mcv::Mat output;
            mcv::equalizeHist(image, output);
            mcv::imwrite(argv[3], output);
            return 0;
        }

        if (cmd == "dft" || cmd == "fourier")
        {
            if (argc != 4)
            {
                printUsage();
                return 1;
            }
            mcv::Mat spectrum;
            mcv::dft(image, spectrum);
            mcv::imwrite(argv[3], dftToVisual(spectrum));
            return 0;
        }

        if (cmd == "dct" || cmd == "cosine")
        {
            if (argc != 4)
            {
                printUsage();
                return 1;
            }
            mcv::Mat coefficients;
            mcv::dct(image, coefficients);
            mcv::imwrite(argv[3], dctToVisual(coefficients));
            return 0;
        }

        if (cmd == "linear")
        {
            if (argc != 6)
            {
                printUsage();
                return 1;
            }
            const auto alpha = parseDouble(argv[4]);
            const auto beta = parseDouble(argv[5]);
            mcv::Mat output;
            image.convertTo(output, -1, alpha, beta);
            mcv::imwrite(argv[3], output);
            return 0;
        }

        if (cmd == "compress")
        {
            if (argc != 4 && argc != 5)
            {
                printUsage();
                return 1;
            }
            const int quality = argc == 5 ? parseInt(argv[4]) : 95;
            const mcv::Mat colorImage = mcv::imread(inputPath, mcv::IMREAD_COLOR_BGR);
            if (colorImage.empty())
            {
                std::cerr << "Error: Failed to load image: " << inputPath << '\n';
                return 2;
            }
            mcv::imwrite(argv[3], colorImage, {mcv::IMWRITE_JPEG_QUALITY, quality});
            return 0;
        }

        if (cmd == "stretch")
        {
            if (argc != 4 && argc != 6)
            {
                printUsage();
                return 1;
            }

            std::uint8_t outLow = 0;
            std::uint8_t outHigh = 255;
            if (argc == 6)
            {
                outLow = static_cast<std::uint8_t>(parseInt(argv[4]));
                outHigh = static_cast<std::uint8_t>(parseInt(argv[5]));
            }

            mcv::Mat output;
            mcv::normalize(image,
                           output,
                           outLow,
                           outHigh,
                           mcv::NORM_MINMAX);
            mcv::imwrite(argv[3], output);
            return 0;
        }

        printUsage();
        return 1;
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Error: " << ex.what() << '\n';
        return 2;
    }
}
