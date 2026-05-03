#include "imgcodecs/imgcodecs.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
enum class NetpbmKind
{
    Pbm,
    Pgm,
    Ppm
};

struct NetpbmHeader
{
    NetpbmKind kind{};
    bool binary{false};
    std::size_t cols{0};
    std::size_t rows{0};
    int maxValue{1};
};

std::string readHeaderToken(std::istream& input)
{
    std::string token;

    char ch = '\0';
    while (input.get(ch))
    {
        if (std::isspace(static_cast<unsigned char>(ch)) != 0)
        {
            continue;
        }
        if (ch == '#')
        {
            input.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }
        token.push_back(ch);
        break;
    }

    while (input.get(ch))
    {
        if (std::isspace(static_cast<unsigned char>(ch)) != 0)
        {
            break;
        }
        token.push_back(ch);
    }

    if (token.empty())
    {
        throw std::runtime_error("Unexpected end of PGM header");
    }

    return token;
}

NetpbmHeader parseHeader(std::istream& input)
{
    const std::string magic = readHeaderToken(input);

    NetpbmHeader header{};
    if (magic == "P1")
    {
        header.kind = NetpbmKind::Pbm;
        header.binary = false;
    }
    else if (magic == "P4")
    {
        header.kind = NetpbmKind::Pbm;
        header.binary = true;
    }
    else if (magic == "P2")
    {
        header.kind = NetpbmKind::Pgm;
        header.binary = false;
    }
    else if (magic == "P5")
    {
        header.kind = NetpbmKind::Pgm;
        header.binary = true;
    }
    else if (magic == "P3")
    {
        header.kind = NetpbmKind::Ppm;
        header.binary = false;
    }
    else if (magic == "P6")
    {
        header.kind = NetpbmKind::Ppm;
        header.binary = true;
    }
    else
    {
        throw std::runtime_error("Only PBM/PGM/PPM formats are supported");
    }

    header.cols = static_cast<std::size_t>(std::stoul(readHeaderToken(input)));
    header.rows = static_cast<std::size_t>(std::stoul(readHeaderToken(input)));

    if (header.rows == 0 || header.cols == 0)
    {
        throw std::runtime_error("Invalid image dimensions");
    }

    if (header.kind != NetpbmKind::Pbm)
    {
        header.maxValue = std::stoi(readHeaderToken(input));
        if (header.maxValue <= 0 || header.maxValue > 65535)
        {
            throw std::runtime_error("Invalid max value in Netpbm header");
        }
    }

    return header;
}

void skipRasterWhitespace(std::istream& input)
{
    char ch = '\0';
    while (input.get(ch))
    {
        if (std::isspace(static_cast<unsigned char>(ch)) != 0)
        {
            continue;
        }
        input.unget();
        return;
    }
    throw std::runtime_error("Unexpected end of file before raster data");
}

std::uint8_t toGrayFromBit(const int bit)
{
    return static_cast<std::uint8_t>(bit == 0 ? 255 : 0);
}

std::uint8_t scaleSampleToByte(const int sample, const int maxValue)
{
    const double scaled = static_cast<double>(sample) / static_cast<double>(maxValue) * 255.0;
    const int rounded = static_cast<int>(std::lround(scaled));
    return static_cast<std::uint8_t>(std::clamp(rounded, 0, 255));
}

int readBinarySample(std::istream& input, const int maxValue)
{
    if (maxValue <= 255)
    {
        const int byte = input.get();
        if (byte == std::char_traits<char>::eof())
        {
            throw std::runtime_error("Unexpected end of binary raster data");
        }
        return byte;
    }

    const int high = input.get();
    const int low = input.get();
    if (high == std::char_traits<char>::eof() || low == std::char_traits<char>::eof())
    {
        throw std::runtime_error("Unexpected end of binary raster data");
    }
    return high << 8 | low;
}

std::string lowercaseExt(const std::string& imagePath)
{
    std::string ext = std::filesystem::path(imagePath).extension().string();
    for (char& ch : ext)
    {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return ext;
}

void writePgm(const mcv::Mat& image, std::ofstream& output)
{
    output << "P5\n" << image.cols() << ' ' << image.rows() << "\n255\n";
    output.write(reinterpret_cast<const char*>(image.data().data()),
                 static_cast<std::streamsize>(image.size()));
}

void writePpm(const mcv::Mat& image, std::ofstream& output)
{
    output << "P6\n" << image.cols() << ' ' << image.rows() << "\n255\n";
    for (const std::uint8_t pixel : image.data())
    {
        const char rgb[3] = {static_cast<char>(pixel), static_cast<char>(pixel),
                             static_cast<char>(pixel)};
        output.write(rgb, 3);
    }
}

void writePbm(const mcv::Mat& image, std::ofstream& output)
{
    output << "P4\n" << image.cols() << ' ' << image.rows() << "\n";

    const std::size_t bytesPerRow = (image.cols() + 7U) / 8U;
    for (std::size_t row = 0; row < image.rows(); ++row)
    {
        for (std::size_t byteIndex = 0; byteIndex < bytesPerRow; ++byteIndex)
        {
            std::uint8_t packed = 0;
            for (std::size_t bit = 0; bit < 8; ++bit)
            {
                const std::size_t col = byteIndex * 8U + bit;
                if (col >= image.cols())
                {
                    continue;
                }
                const std::uint8_t pixel = image.at(row, col);
                const std::uint8_t pbmBit = pixel < 128U ? 1U : 0U;
                packed |= static_cast<std::uint8_t>(pbmBit << (7U - bit));
            }
            output.put(static_cast<char>(packed));
        }
    }
}
} // namespace

namespace mcv {
Mat imread(const std::string& filename, const int flags)
{
    if (flags != IMREAD_GRAYSCALE && flags != IMREAD_COLOR_BGR)
    {
        throw std::invalid_argument("Unsupported imread flag in this subset");
    }

    std::ifstream input(filename, std::ios::binary);
    if (!input)
    {
        throw std::runtime_error("Failed to open image: " + filename);
    }

    const auto [kind, binary, cols, rows, maxValue] = parseHeader(input);
    Mat image(rows, cols);

    if (binary)
    {
        skipRasterWhitespace(input);
    }

    if (kind == NetpbmKind::Pbm)
    {
        if (binary)
        {
            const std::size_t bytesPerRow = (cols + 7U) / 8U;
            for (std::size_t row = 0; row < rows; ++row)
            {
                for (std::size_t byteIndex = 0; byteIndex < bytesPerRow; ++byteIndex)
                {
                    const int byte = input.get();
                    if (byte == std::char_traits<char>::eof())
                    {
                        throw std::runtime_error("PBM raster data size mismatch");
                    }
                    for (std::size_t bit = 0; bit < 8; ++bit)
                    {
                        const std::size_t col = byteIndex * 8U + bit;
                        if (col >= cols)
                        {
                            continue;
                        }
                        const int pbmBit = byte >> (7U - bit) & 0x1;
                        image.set(row, col, toGrayFromBit(pbmBit));
                    }
                }
            }
            return image;
        }

        for (std::size_t i = 0; i < image.size(); ++i)
        {
            const int pbmBit = std::stoi(readHeaderToken(input));
            if (pbmBit != 0 && pbmBit != 1)
            {
                throw std::runtime_error("Invalid PBM pixel value");
            }
            image.data()[i] = toGrayFromBit(pbmBit);
        }
        return image;
    }

    if (kind == NetpbmKind::Pgm)
    {
        for (std::size_t i = 0; i < image.size(); ++i)
        {
            const int sample = binary
                                   ? readBinarySample(input, maxValue)
                                   : std::stoi(readHeaderToken(input));
            if (sample < 0 || sample > maxValue)
            {
                throw std::runtime_error("Invalid PGM pixel value");
            }
            image.data()[i] = scaleSampleToByte(sample, maxValue);
        }
        return image;
    }

    for (std::size_t i = 0; i < image.size(); ++i)
    {
        const int r = binary
                          ? readBinarySample(input, maxValue)
                          : std::stoi(readHeaderToken(input));
        const int g = binary
                          ? readBinarySample(input, maxValue)
                          : std::stoi(readHeaderToken(input));
        const int b = binary
                          ? readBinarySample(input, maxValue)
                          : std::stoi(readHeaderToken(input));

        if (r < 0 || r > maxValue || g < 0 || g > maxValue || b < 0 || b > maxValue)
        {
            throw std::runtime_error("Invalid PPM pixel value");
        }

        const double rNorm = static_cast<double>(r) / static_cast<double>(maxValue);
        const double gNorm = static_cast<double>(g) / static_cast<double>(maxValue);
        const double bNorm = static_cast<double>(b) / static_cast<double>(maxValue);
        const int gray = static_cast<int>(std::lround(
            (0.299 * rNorm + 0.587 * gNorm + 0.114 * bNorm) * 255.0));
        image.data()[i] = static_cast<std::uint8_t>(std::clamp(gray, 0, 255));
    }

    return image;
}

bool imwrite(const std::string& filename, const Mat& img, const std::vector<int>& params)
{
    if (!params.empty())
    {
        throw std::invalid_argument("imwrite params are not supported in this subset");
    }
    if (img.empty())
    {
        throw std::invalid_argument("Cannot save an empty image");
    }

    std::ofstream output(filename, std::ios::binary);
    if (!output)
    {
        throw std::runtime_error("Failed to create output image: " + filename);
    }

    if (const std::string ext = lowercaseExt(filename); ext == ".pbm")
    {
        writePbm(img, output);
    }
    else if (ext == ".ppm")
    {
        writePpm(img, output);
    }
    else
    {
        writePgm(img, output);
    }

    if (!output.good())
    {
        throw std::runtime_error("Failed while writing output image: " + filename);
    }

    return true;
}
} // namespace mcv
