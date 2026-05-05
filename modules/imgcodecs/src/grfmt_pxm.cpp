#include "imgcodecs/imgcodecs.hpp"

#include "grfmt_pxm.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace
{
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

    enum class ReadOutputMode
    {
        Native,
        Gray,
        Color
    };

    bool hasFlag(const int flags, const int flag)
    {
        return (flags & flag) != 0;
    }

    ReadOutputMode resolveReadMode(const int flags)
    {
        if (flags == mcv::IMREAD_GRAYSCALE)
        {
            return ReadOutputMode::Gray;
        }
        if (hasFlag(flags, mcv::IMREAD_COLOR_BGR))
        {
            return ReadOutputMode::Color;
        }
        if (hasFlag(flags, mcv::IMREAD_UNCHANGED) || hasFlag(flags, mcv::IMREAD_ANYDEPTH) || hasFlag(
            flags,
            mcv::IMREAD_ANYCOLOR))
        {
            return ReadOutputMode::Native;
        }
        return ReadOutputMode::Color;
    }

    std::size_t sampleBytes(const mcv::Mat::Depth depth)
    {
        switch (depth)
        {
        case mcv::Mat::DEPTH_8U: return 1;
        case mcv::Mat::DEPTH_16U: return 2;
        case mcv::Mat::DEPTH_32F: return 4;
        }
        return 1;
    }

    double sampleToDouble(const mcv::Mat& image,
                          const std::size_t pixelIndex,
                          const std::size_t channel)
    {
        const std::size_t base = (pixelIndex * image.channels() + channel) * sampleBytes(image.depth());
        const std::uint8_t* ptr = image.data().data() + base;
        switch (image.depth())
        {
        case mcv::Mat::DEPTH_8U: return ptr[0];
        case mcv::Mat::DEPTH_16U: return static_cast<std::uint16_t>(ptr[0]) |
                static_cast<std::uint16_t>(ptr[1]) << 8U;
        case mcv::Mat::DEPTH_32F:
            {
                float value = 0.0F;
                std::memcpy(&value, ptr, sizeof(float));
                return value;
            }
        }
        return 0.0;
    }

    std::uint8_t sampleToByte(const mcv::Mat& image,
                              const std::size_t pixelIndex,
                              const std::size_t channel)
    {
        const double value = sampleToDouble(image, pixelIndex, channel);
        if (image.depth() == mcv::Mat::DEPTH_16U)
        {
            return static_cast<std::uint8_t>(
                std::clamp(static_cast<int>(std::lround(value * 255.0 / 65535.0)), 0, 255));
        }
        if (image.depth() == mcv::Mat::DEPTH_32F)
        {
            return static_cast<std::uint8_t>(std::clamp(
                static_cast<int>(std::lround(value <= 1.0 ? value * 255.0 : value)),
                0,
                255));
        }
        return static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(value)), 0, 255));
    }

    std::uint16_t sampleToWord(const mcv::Mat& image,
                               const std::size_t pixelIndex,
                               const std::size_t channel)
    {
        const double value = sampleToDouble(image, pixelIndex, channel);
        if (image.depth() == mcv::Mat::DEPTH_8U)
        {
            return static_cast<std::uint16_t>(std::clamp(
                static_cast<int>(std::lround(value * 65535.0 / 255.0)),
                0,
                65535));
        }
        if (image.depth() == mcv::Mat::DEPTH_32F)
        {
            return static_cast<std::uint16_t>(std::clamp(
                static_cast<int>(std::lround(value <= 1.0 ? value * 65535.0 : value)),
                0,
                65535));
        }
        return static_cast<std::uint16_t>(std::clamp(static_cast<int>(std::lround(value)), 0, 65535));
    }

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
            throw std::runtime_error("Unexpected end of PNM header");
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

    void writePgm(const mcv::Mat& image, std::ofstream& output)
    {
        if (image.channels() != 1 && image.channels() != 3)
        {
            throw std::invalid_argument("Only 1-channel or 3-channel images can be written as PGM");
        }

        const bool use16Bit = image.depth() == mcv::Mat::DEPTH_16U;
        const int maxValue = use16Bit ? 65535 : 255;
        output << "P5\n" << image.cols() << ' ' << image.rows() << '\n' << maxValue << '\n';

        const std::size_t pixelCount = image.rows() * image.cols();
        if (image.channels() == 1)
        {
            for (std::size_t pixel = 0; pixel < pixelCount; ++pixel)
            {
                if (use16Bit)
                {
                    const std::uint16_t sample = sampleToWord(image, pixel, 0);
                    output.put(static_cast<char>(sample >> 8U & 0xFFU));
                    output.put(static_cast<char>(sample & 0xFFU));
                }
                else
                {
                    output.put(static_cast<char>(sampleToByte(image, pixel, 0)));
                }
            }
            return;
        }

        for (std::size_t pixel = 0; pixel < pixelCount; ++pixel)
        {
            if (use16Bit)
            {
                const int gray = static_cast<int>(std::lround(0.299 * sampleToDouble(image, pixel, 2) +
                    0.587 * sampleToDouble(image, pixel, 1) +
                    0.114 * sampleToDouble(image, pixel, 0)));
                const std::uint16_t sample = static_cast<std::uint16_t>(std::clamp(gray, 0, 65535));
                output.put(static_cast<char>(sample >> 8U & 0xFFU));
                output.put(static_cast<char>(sample & 0xFFU));
            }
            else
            {
                const int gray = static_cast<int>(std::lround(0.299 * sampleToDouble(image, pixel, 2) +
                    0.587 * sampleToDouble(image, pixel, 1) +
                    0.114 * sampleToDouble(image, pixel, 0)));
                output.put(static_cast<char>(std::clamp(gray, 0, 255)));
            }
        }
    }

    void writePpm(const mcv::Mat& image, std::ofstream& output)
    {
        if (image.channels() != 1 && image.channels() != 3)
        {
            throw std::invalid_argument("Only 1-channel or 3-channel images can be written as PPM");
        }

        const bool use16Bit = image.depth() == mcv::Mat::DEPTH_16U;
        const int maxValue = use16Bit ? 65535 : 255;
        output << "P6\n" << image.cols() << ' ' << image.rows() << '\n' << maxValue << '\n';

        const std::size_t pixelCount = image.rows() * image.cols();
        if (image.channels() == 1)
        {
            for (std::size_t pixel = 0; pixel < pixelCount; ++pixel)
            {
                if (use16Bit)
                {
                    const std::uint16_t sample = sampleToWord(image, pixel, 0);
                    for (int i = 0; i < 3; ++i)
                    {
                        output.put(static_cast<char>(sample >> 8U & 0xFFU));
                        output.put(static_cast<char>(sample & 0xFFU));
                    }
                }
                else
                {
                    const std::uint8_t pixelValue = sampleToByte(image, pixel, 0);
                    const char rgb[3] = {
                        static_cast<char>(pixelValue), static_cast<char>(pixelValue),
                        static_cast<char>(pixelValue)
                    };
                    output.write(rgb, 3);
                }
            }
            return;
        }

        for (std::size_t pixel = 0; pixel < pixelCount; ++pixel)
        {
            if (use16Bit)
            {
                const std::uint16_t rgb[3] = {
                    sampleToWord(image, pixel, 2),
                    sampleToWord(image, pixel, 1),
                    sampleToWord(image, pixel, 0)
                };
                for (const std::uint16_t sample : rgb)
                {
                    output.put(static_cast<char>(sample >> 8U & 0xFFU));
                    output.put(static_cast<char>(sample & 0xFFU));
                }
            }
            else
            {
                const char rgb[3] = {
                    static_cast<char>(sampleToByte(image, pixel, 2)),
                    static_cast<char>(sampleToByte(image, pixel, 1)),
                    static_cast<char>(sampleToByte(image, pixel, 0))
                };
                output.write(rgb, 3);
            }
        }
    }

    void writePbm(const mcv::Mat& image, std::ofstream& output)
    {
        if (image.channels() != 1 && image.channels() != 3)
        {
            throw std::invalid_argument("Only 1-channel or 3-channel images can be written as PBM");
        }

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
                    const std::size_t pixelIndex = row * image.cols() + col;
                    const std::uint8_t pixel = image.channels() == 1U
                                                   ? sampleToByte(image, pixelIndex, 0)
                                                   : static_cast<std::uint8_t>(std::clamp(
                                                       static_cast<int>(std::lround(
                                                           0.299 * sampleToDouble(image, pixelIndex, 2)
                                                           +
                                                           0.587 * sampleToDouble(image, pixelIndex, 1)
                                                           +
                                                           0.114 * sampleToDouble(
                                                               image,
                                                               pixelIndex,
                                                               0))),
                                                       0,
                                                       255));
                    const std::uint8_t pbmBit = pixel < 128U ? 1U : 0U;
                    packed |= static_cast<std::uint8_t>(pbmBit << (7U - bit));
                }
                output.put(static_cast<char>(packed));
            }
        }
    }
} // namespace

namespace mcv
{
    PxMDecoder::PxMDecoder(std::string filename, const int flags) :
        filename_(std::move(filename)), flags_(flags)
    {
    }

    bool PxMDecoder::readHeader()
    {
        if (flags_ < 0)
        {
            throw std::invalid_argument("Unsupported imread flag");
        }

        std::ifstream input(filename_, std::ios::binary);
        if (!input)
        {
            throw std::runtime_error("Failed to open image: " + filename_);
        }

        const auto [kind, binary, cols, rows, maxValue] = parseHeader(input);
        mode_ = kind == NetpbmKind::Pbm
                    ? PXM_TYPE_PBM
                    : kind == NetpbmKind::Pgm
                    ? PXM_TYPE_PGM
                    : PXM_TYPE_PPM;
        binary_ = binary;
        cols_ = cols;
        rows_ = rows;
        maxValue_ = maxValue;
        dataPos_ = input.tellg();
        headerRead_ = true;
        return true;
    }

    bool PxMDecoder::readData(Mat& img)
    {
        if (!headerRead_ && !readHeader())
        {
            return false;
        }

        std::ifstream input(filename_, std::ios::binary);
        if (!input)
        {
            throw std::runtime_error("Failed to open image: " + filename_);
        }

        input.seekg(dataPos_, std::ios::beg);
        if (!input)
        {
            throw std::runtime_error("Failed to seek PNM raster data");
        }

        if (binary_)
        {
            skipRasterWhitespace(input);
        }

        const ReadOutputMode mode = resolveReadMode(flags_);
        const std::size_t outChannels = mode == ReadOutputMode::Color
                                            ? 3U
                                            : mode == ReadOutputMode::Native
                                            ? (mode_ == PXM_TYPE_PPM ? 3U : 1U)
                                            : 1U;
        const bool preserveDepth = hasFlag(flags_, IMREAD_ANYDEPTH) || hasFlag(
            flags_,
            IMREAD_UNCHANGED);
        const Mat::Depth outDepth = preserveDepth
                                        ? (mode_ == PXM_TYPE_PBM || maxValue_ <= 255
                                               ? Mat::DEPTH_8U
                                               : Mat::DEPTH_16U)
                                        : Mat::DEPTH_8U;
        const bool nativeGray = mode == ReadOutputMode::Gray || (
            mode == ReadOutputMode::Native && mode_ !=
            PXM_TYPE_PPM);
        const bool nativeColor = mode == ReadOutputMode::Color || (
            mode == ReadOutputMode::Native && mode_ ==
            PXM_TYPE_PPM);
        img = Mat(rows_, cols_, outChannels, outDepth);

        if (mode_ == PXM_TYPE_PBM)
        {
            const std::size_t pixelCount = rows_ * cols_;
            if (binary_)
            {
                const std::size_t bytesPerRow = (cols_ + 7U) / 8U;
                for (std::size_t row = 0; row < rows_; ++row)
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
                            if (col >= cols_)
                            {
                                continue;
                            }
                            const int pbmBit = byte >> (7U - bit) & 0x1;
                            if (nativeGray)
                            {
                                if (outDepth == Mat::DEPTH_8U)
                                {
                                    img.data()[row * cols_ + col] = static_cast<std::uint8_t>(
                                        pbmBit == 0 ? 255 : 0);
                                }
                                else
                                {
                                    const std::size_t base = (row * cols_ + col) * 2U;
                                    const auto sample = static_cast<std::uint16_t>(pbmBit == 0
                                            ? maxValue_
                                            : 0);
                                    img.data()[base + 0] = static_cast<std::uint8_t>(sample & 0xFFU);
                                    img.data()[base + 1] = static_cast<std::uint8_t>(
                                        (sample >> 8U) & 0xFFU);
                                }
                            }
                            else
                            {
                                const std::size_t base = (row * cols_ + col) * outChannels * (
                                    outDepth == Mat::DEPTH_16U ? 2U : 1U);
                                const auto gray = static_cast<std::uint8_t>(pbmBit == 0 ? 255 : 0);
                                img.data()[base + 0] = gray;
                                img.data()[base + 1] = gray;
                                img.data()[base + 2] = gray;
                            }
                        }
                    }
                }
                return true;
            }

            for (std::size_t i = 0; i < pixelCount; ++i)
            {
                const int pbmBit = std::stoi(readHeaderToken(input));
                if (pbmBit != 0 && pbmBit != 1)
                {
                    throw std::runtime_error("Invalid PBM pixel value");
                }
                if (nativeGray)
                {
                    if (outDepth == Mat::DEPTH_8U)
                    {
                        img.data()[i] = static_cast<std::uint8_t>(pbmBit == 0 ? 255 : 0);
                    }
                    else
                    {
                        const auto sample = static_cast<std::uint16_t>(pbmBit == 0 ? maxValue_ : 0);
                        const std::size_t base = i * 2U;
                        img.data()[base + 0] = static_cast<std::uint8_t>(sample & 0xFFU);
                        img.data()[base + 1] = static_cast<std::uint8_t>((sample >> 8U) & 0xFFU);
                    }
                }
                else
                {
                    const std::size_t base = i * outChannels * (outDepth == Mat::DEPTH_16U
                                                                    ? 2U
                                                                    : 1U);
                    const auto gray = static_cast<std::uint8_t>(pbmBit == 0 ? 255 : 0);
                    img.data()[base + 0] = gray;
                    img.data()[base + 1] = gray;
                    img.data()[base + 2] = gray;
                }
            }
            return true;
        }

        if (mode_ == PXM_TYPE_PGM)
        {
            const std::size_t pixelCount = rows_ * cols_;
            for (std::size_t i = 0; i < pixelCount; ++i)
            {
                const int sample = binary_
                                       ? readBinarySample(input, maxValue_)
                                       : std::stoi(readHeaderToken(input));
                if (sample < 0 || sample > maxValue_)
                {
                    throw std::runtime_error("Invalid PGM pixel value");
                }
                if (nativeGray)
                {
                    if (outDepth == Mat::DEPTH_8U)
                    {
                        img.data()[i] = scaleSampleToByte(sample, maxValue_);
                    }
                    else
                    {
                        const std::size_t base = i * 2U;
                        const std::uint16_t nativeSample = static_cast<std::uint16_t>(std::clamp(
                            sample,
                            0,
                            maxValue_));
                        img.data()[base + 0] = static_cast<std::uint8_t>(nativeSample & 0xFFU);
                        img.data()[base + 1] = static_cast<std::uint8_t>((nativeSample >> 8U) & 0xFFU);
                    }
                }
                else
                {
                    const std::size_t base = i * outChannels * (outDepth == Mat::DEPTH_16U
                                                                    ? 2U
                                                                    : 1U);
                    if (outDepth == Mat::DEPTH_8U)
                    {
                        const std::uint8_t gray = scaleSampleToByte(sample, maxValue_);
                        img.data()[base + 0] = gray;
                        img.data()[base + 1] = gray;
                        img.data()[base + 2] = gray;
                    }
                    else
                    {
                        const std::uint16_t nativeSample = static_cast<std::uint16_t>(std::clamp(
                            sample,
                            0,
                            maxValue_));
                        for (std::size_t ch = 0; ch < 3U; ++ch)
                        {
                            const std::size_t dst = base + ch * 2U;
                            img.data()[dst + 0] = static_cast<std::uint8_t>(nativeSample & 0xFFU);
                            img.data()[dst + 1] = static_cast<std::uint8_t>(
                                (nativeSample >> 8U) & 0xFFU);
                        }
                    }
                }
            }
            return true;
        }

        const std::size_t pixelCount = rows_ * cols_;
        for (std::size_t i = 0; i < pixelCount; ++i)
        {
            const int r = binary_
                              ? readBinarySample(input, maxValue_)
                              : std::stoi(readHeaderToken(input));
            const int g = binary_
                              ? readBinarySample(input, maxValue_)
                              : std::stoi(readHeaderToken(input));
            const int b = binary_
                              ? readBinarySample(input, maxValue_)
                              : std::stoi(readHeaderToken(input));

            if (r < 0 || r > maxValue_ || g < 0 || g > maxValue_ || b < 0 || b > maxValue_)
            {
                throw std::runtime_error("Invalid PPM pixel value");
            }

            if (nativeGray)
            {
                const int grayRaw = static_cast<int>(std::lround(0.299 * static_cast<double>(r) +
                    0.587 * static_cast<double>(g) +
                    0.114 * static_cast<double>(b)));
                if (outDepth == Mat::DEPTH_8U)
                {
                    const std::uint8_t gray = scaleSampleToByte(grayRaw, maxValue_);
                    img.data()[i] = gray;
                }
                else
                {
                    const std::uint16_t sample = static_cast<std::uint16_t>(std::clamp(
                        grayRaw,
                        0,
                        maxValue_));
                    const std::size_t base = i * 2U;
                    img.data()[base + 0] = static_cast<std::uint8_t>(sample & 0xFFU);
                    img.data()[base + 1] = static_cast<std::uint8_t>((sample >> 8U) & 0xFFU);
                }
            }
            else if (nativeColor)
            {
                const std::size_t base = i * outChannels * (outDepth == Mat::DEPTH_16U ? 2U : 1U);
                if (outDepth == Mat::DEPTH_8U)
                {
                    img.data()[base + 0] = scaleSampleToByte(b, maxValue_);
                    img.data()[base + 1] = scaleSampleToByte(g, maxValue_);
                    img.data()[base + 2] = scaleSampleToByte(r, maxValue_);
                }
                else
                {
                    const std::uint16_t samples[3] = {
                        static_cast<std::uint16_t>(b),
                        static_cast<std::uint16_t>(g),
                        static_cast<std::uint16_t>(r)
                    };
                    for (std::size_t ch = 0; ch < 3U; ++ch)
                    {
                        const std::size_t dst = base + ch * 2U;
                        img.data()[dst + 0] = static_cast<std::uint8_t>(samples[ch] & 0xFFU);
                        img.data()[dst + 1] = static_cast<std::uint8_t>((samples[ch] >> 8U) & 0xFFU);
                    }
                }
            }
        }

        return true;
    }

    void PxMDecoder::close()
    {
    }

    PxMEncoder::PxMEncoder(const PxMMode mode, std::string filename) :
        mode_(mode), filename_(std::move(filename))
    {
    }

    bool PxMEncoder::write(const Mat& img, const std::vector<int>& params) const
    {
        if (!params.empty())
        {
            throw std::invalid_argument("imwrite params are not supported");
        }
        if (img.empty())
        {
            throw std::invalid_argument("Cannot save an empty image");
        }

        std::ofstream output(filename_, std::ios::binary);
        if (!output)
        {
            throw std::runtime_error("Failed to create output image: " + filename_);
        }

        switch (mode_ == PXM_TYPE_AUTO ? (img.channels() == 3U ? PXM_TYPE_PPM : PXM_TYPE_PGM) : mode_)
        {
        case PXM_TYPE_PBM: writePbm(img, output);
            break;
        case PXM_TYPE_PPM: writePpm(img, output);
            break;
        case PXM_TYPE_PGM:
        case PXM_TYPE_AUTO:
        default: writePgm(img, output);
            break;
        }

        if (!output.good())
        {
            throw std::runtime_error("Failed while writing output image: " + filename_);
        }

        return true;
    }
} // namespace mcv
