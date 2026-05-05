#include "imgcodecs/imgcodecs.hpp"

#include "grfmt_bmp.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <utility>
#include <stdexcept>

namespace
{
    constexpr std::uint16_t kBmpMagic = 0x4D42; // 'BM'
    constexpr std::uint32_t kBmpInfoHeaderSize = 40;
    constexpr std::uint32_t kBmpPaletteEntries = 256;

    template <typename T>
    T readLittleEndian(std::istream& input)
    {
        std::array<std::uint8_t, sizeof(T)> bytes{};
        if (!input.read(reinterpret_cast<char*>(bytes.data()),
                        static_cast<std::streamsize>(bytes.size())))
        {
            throw std::runtime_error("Unexpected end of BMP stream");
        }

        std::uint64_t value = 0;
        for (std::size_t i = 0; i < bytes.size(); ++i)
        {
            value |= static_cast<std::uint64_t>(bytes[i]) << (8U * i);
        }
        return static_cast<T>(value);
    }

    template <>
    std::int32_t readLittleEndian<std::int32_t>(std::istream& input)
    {
        return static_cast<std::int32_t>(readLittleEndian<std::uint32_t>(input));
    }

    void writeLittleEndian16(std::ostream& output, const std::uint16_t value)
    {
        const char bytes[2] = {
            static_cast<char>(value & 0xFFU),
            static_cast<char>(value >> 8U & 0xFFU)
        };
        output.write(bytes, 2);
    }

    void writeLittleEndian32(std::ostream& output, const std::uint32_t value)
    {
        const char bytes[4] = {
            static_cast<char>(value & 0xFFU),
            static_cast<char>(value >> 8U & 0xFFU),
            static_cast<char>(value >> 16U & 0xFFU),
            static_cast<char>(value >> 24U & 0xFFU)
        };
        output.write(bytes, 4);
    }

    [[nodiscard]] std::uint32_t bmpRowStride(const std::size_t width, const std::uint32_t bitsPerPixel)
    {
        return static_cast<std::uint32_t>((width * bitsPerPixel + 31U) / 32U * 4U);
    }

    [[nodiscard]] std::uint8_t rgbToGray(const std::uint8_t b,
                                         const std::uint8_t g,
                                         const std::uint8_t r)
    {
        const int gray = static_cast<int>(std::lround(0.114 * static_cast<double>(b) +
            0.587 * static_cast<double>(g) +
            0.299 * static_cast<double>(r)));
        return static_cast<std::uint8_t>(std::clamp(gray, 0, 255));
    }

    [[nodiscard]] std::uint8_t paletteToGray(const std::array<std::uint8_t, 4>& entry)
    {
        return rgbToGray(entry[0], entry[1], entry[2]);
    }

    void paletteToBgr(const std::array<std::uint8_t, 4>& entry, std::uint8_t* dst)
    {
        dst[0] = entry[0];
        dst[1] = entry[1];
        dst[2] = entry[2];
    }

    bool readBmpHeader(std::istream& input,
                       int& width,
                       int& height,
                       std::uint16_t& bitsPerPixel,
                       std::uint32_t& compression,
                       std::uint32_t& colorsUsed,
                       std::uint32_t& dataOffset,
                       std::uint32_t& infoHeaderSize)
    {
        if (const auto magic = readLittleEndian<std::uint16_t>(input); magic != kBmpMagic)
        {
            return false;
        }

        (void)readLittleEndian<std::uint32_t>(input);
        (void)readLittleEndian<std::uint16_t>(input);
        (void)readLittleEndian<std::uint16_t>(input);
        dataOffset = readLittleEndian<std::uint32_t>(input);

        infoHeaderSize = readLittleEndian<std::uint32_t>(input);
        if (infoHeaderSize < kBmpInfoHeaderSize)
        {
            throw std::runtime_error("Unsupported BMP info header size");
        }

        width = readLittleEndian<std::int32_t>(input);
        height = readLittleEndian<std::int32_t>(input);
        const auto planes = readLittleEndian<std::uint16_t>(input);
        bitsPerPixel = readLittleEndian<std::uint16_t>(input);
        compression = readLittleEndian<std::uint32_t>(input);
        (void)readLittleEndian<std::uint32_t>(input);
        (void)readLittleEndian<std::int32_t>(input);
        (void)readLittleEndian<std::int32_t>(input);
        colorsUsed = readLittleEndian<std::uint32_t>(input);
        (void)readLittleEndian<std::uint32_t>(input);

        if (planes != 1)
        {
            throw std::runtime_error("Unsupported BMP planes value");
        }

        if (width <= 0 || height == 0)
        {
            throw std::runtime_error("Invalid BMP dimensions");
        }

        if (infoHeaderSize > kBmpInfoHeaderSize)
        {
            input.ignore(infoHeaderSize - kBmpInfoHeaderSize);
            if (!input)
            {
                throw std::runtime_error("Unexpected end of BMP extended header");
            }
        }

        return true;
    }

    void decodeBmpPixels(std::istream& input,
                         mcv::Mat& image,
                         const int width,
                         const int height,
                         const std::uint16_t bitsPerPixel,
                         const std::uint32_t compression,
                         const std::uint32_t colorsUsed,
                         const std::uint32_t dataOffset,
                         const std::uint32_t infoHeaderSize,
                         const std::size_t outChannels,
                         const mcv::Mat::Depth outDepth)
    {
        if (compression != 0)
        {
            throw std::runtime_error("Only uncompressed BMP images are supported");
        }

        const bool topDown = height < 0;
        const auto rows = static_cast<std::size_t>(topDown
                                                       ? -static_cast<std::int64_t>(height)
                                                       : static_cast<std::int64_t>(height));
        const auto cols = static_cast<std::size_t>(width);
        image = mcv::Mat(rows, cols, outChannels, outDepth);

        std::vector<std::array<std::uint8_t, 4>> palette;
        input.clear();
        const auto paletteOffset = static_cast<std::streamoff>(14) + static_cast<std::streamoff>(
            infoHeaderSize);
        input.seekg(paletteOffset, std::ios::beg);
        if (!input)
        {
            throw std::runtime_error("Failed to seek BMP palette data");
        }

        if (bitsPerPixel <= 8)
        {
            const std::uint32_t paletteSize = colorsUsed != 0U ? colorsUsed : 1U << bitsPerPixel;
            palette.resize(paletteSize);
            for (std::uint32_t i = 0; i < paletteSize; ++i)
            {
                std::array<std::uint8_t, 4> entry{};
                if (!input.read(reinterpret_cast<char*>(entry.data()), 4))
                {
                    throw std::runtime_error("Unexpected end of BMP palette");
                }
                palette[i] = entry;
            }
        }

        input.seekg(dataOffset, std::ios::beg);
        if (!input)
        {
            throw std::runtime_error("Failed to seek BMP pixel data");
        }

        const std::uint32_t rowStride = bmpRowStride(cols, bitsPerPixel);
        std::vector<std::uint8_t> rowBuffer(rowStride);

        for (std::size_t row = 0; row < rows; ++row)
        {
            if (!input.read(reinterpret_cast<char*>(rowBuffer.data()),
                            static_cast<std::streamsize>(rowBuffer.size())))
            {
                throw std::runtime_error("Unexpected end of BMP pixel data");
            }

            const std::size_t dstRow = topDown ? row : rows - 1U - row;
            const std::size_t bytesPerSample = outDepth == mcv::Mat::DEPTH_16U ? 2U : 1U;
            std::uint8_t* dst = image.data().data() + dstRow * cols * outChannels * bytesPerSample;

            switch (bitsPerPixel)
            {
            case 1: for (std::size_t col = 0; col < cols; ++col)
                {
                    const auto index = static_cast<std::uint8_t>(
                        rowBuffer[col / 8U] >> (7U - col % 8U) & 0x1U);
                    if (outChannels == 1U)
                    {
                        dst[col] = palette.empty()
                                       ? static_cast<std::uint8_t>(index ? 0 : 255)
                                       : paletteToGray(palette[index]);
                    }
                    else
                    {
                        const std::size_t base = col * outChannels;
                        if (palette.empty())
                        {
                            const auto gray = static_cast<std::uint8_t>(index ? 0 : 255);
                            dst[base + 0] = gray;
                            dst[base + 1] = gray;
                            dst[base + 2] = gray;
                        }
                        else
                        {
                            paletteToBgr(palette[index], dst + base);
                        }
                    }
                }
                break;
            case 4: for (std::size_t col = 0; col < cols; ++col)
                {
                    const std::uint8_t byte = rowBuffer[col / 2U];
                    const auto index = static_cast<std::uint8_t>(col % 2U == 0U
                                                                     ? byte >> 4U
                                                                     : byte & 0x0FU);
                    if (outChannels == 1U)
                    {
                        dst[col] = palette.empty()
                                       ? static_cast<std::uint8_t>(index * 17U)
                                       : paletteToGray(palette[index]);
                    }
                    else
                    {
                        const std::size_t base = col * outChannels;
                        if (palette.empty())
                        {
                            const auto gray = static_cast<std::uint8_t>(index * 17U);
                            dst[base + 0] = gray;
                            dst[base + 1] = gray;
                            dst[base + 2] = gray;
                        }
                        else
                        {
                            paletteToBgr(palette[index], dst + base);
                        }
                    }
                }
                break;
            case 8: for (std::size_t col = 0; col < cols; ++col)
                {
                    const std::uint8_t index = rowBuffer[col];
                    if (outChannels == 1U)
                    {
                        dst[col] = palette.empty() ? index : paletteToGray(palette[index]);
                    }
                    else
                    {
                        const std::size_t base = col * outChannels;
                        if (palette.empty())
                        {
                            dst[base + 0] = index;
                            dst[base + 1] = index;
                            dst[base + 2] = index;
                        }
                        else
                        {
                            paletteToBgr(palette[index], dst + base);
                        }
                    }
                }
                break;
            case 24: for (std::size_t col = 0; col < cols; ++col)
                {
                    const std::size_t base = col * 3U;
                    if (outChannels == 1U)
                    {
                        dst[col] = rgbToGray(rowBuffer[base + 0],
                                             rowBuffer[base + 1],
                                             rowBuffer[base + 2]);
                    }
                    else
                    {
                        dst[base + 0] = rowBuffer[base + 0];
                        dst[base + 1] = rowBuffer[base + 1];
                        dst[base + 2] = rowBuffer[base + 2];
                    }
                }
                break;
            case 32: for (std::size_t col = 0; col < cols; ++col)
                {
                    const std::size_t base = col * 4U;
                    if (outChannels == 1U)
                    {
                        dst[col] = rgbToGray(rowBuffer[base + 0],
                                             rowBuffer[base + 1],
                                             rowBuffer[base + 2]);
                    }
                    else
                    {
                        const std::size_t dstBase = col * outChannels;
                        dst[dstBase + 0] = rowBuffer[base + 0];
                        dst[dstBase + 1] = rowBuffer[base + 1];
                        dst[dstBase + 2] = rowBuffer[base + 2];
                    }
                }
                break;
            case 16:
                {
                    auto extract = [outDepth](const std::uint16_t value,
                                              const std::uint32_t mask) -> std::uint16_t
                    {
                        if (mask == 0U)
                        {
                            return 0U;
                        }

                        const unsigned shift = std::countr_zero(mask);
                        const unsigned bits = std::popcount(mask);
                        const std::uint32_t raw = (static_cast<std::uint32_t>(value) & mask) >> shift;
                        const std::uint32_t maxRaw = (1U << bits) - 1U;
                        const double scale = outDepth == mcv::Mat::DEPTH_16U ? 65535.0 : 255.0;
                        return static_cast<std::uint16_t>(std::lround(
                            static_cast<double>(raw) * scale / static_cast<double>(maxRaw)));
                    };

                    for (std::size_t col = 0; col < cols; ++col)
                    {
                        constexpr std::uint32_t blueMask = 0x001FU;
                        constexpr std::uint32_t greenMask = 0x03E0U;
                        constexpr std::uint32_t redMask = 0x7C00U;
                        const std::size_t base = col * 2U;
                        const std::uint16_t value = static_cast<std::uint16_t>(rowBuffer[base + 0]) |
                            static_cast<std::uint16_t>(rowBuffer[base + 1]) <<
                            8U;
                        const std::uint16_t r = extract(value, redMask);
                        const std::uint16_t g = extract(value, greenMask);
                        const std::uint16_t b = extract(value, blueMask);

                        if (outChannels == 1U)
                        {
                            if (outDepth == mcv::Mat::DEPTH_16U)
                            {
                                const auto gray = static_cast<std::uint16_t>(std::lround(
                                    0.114 * static_cast<double>(b) +
                                    0.587 * static_cast<double>(g) +
                                    0.299 * static_cast<double>(r)));
                                const std::size_t dstBase = col * 2U;
                                dst[dstBase + 0] = static_cast<std::uint8_t>(gray & 0xFFU);
                                dst[dstBase + 1] = static_cast<std::uint8_t>(gray >> 8U & 0xFFU);
                            }
                            else
                            {
                                dst[col] = rgbToGray(static_cast<std::uint8_t>(b),
                                                     static_cast<std::uint8_t>(g),
                                                     static_cast<std::uint8_t>(r));
                            }
                        }
                        else
                        {
                            const std::size_t dstBase =
                                col * outChannels * (outDepth == mcv::Mat::DEPTH_16U ? 2U : 1U);
                            if (outDepth == mcv::Mat::DEPTH_16U)
                            {
                                const std::uint16_t samples[3] = {b, g, r};
                                for (std::size_t ch = 0; ch < 3U; ++ch)
                                {
                                    const std::size_t dstWord = dstBase + ch * 2U;
                                    dst[dstWord + 0] = static_cast<std::uint8_t>(samples[ch] & 0xFFU);
                                    dst[dstWord + 1] = static_cast<std::uint8_t>(
                                        samples[ch] >> 8U & 0xFFU);
                                }
                            }
                            else
                            {
                                dst[dstBase + 0] = static_cast<std::uint8_t>(b);
                                dst[dstBase + 1] = static_cast<std::uint8_t>(g);
                                dst[dstBase + 2] = static_cast<std::uint8_t>(r);
                            }
                        }
                    }
                    break;
                }
            default: throw std::runtime_error("Unsupported BMP bit depth");
            }
        }
    }

    bool writeBmpImpl(std::ostream& output, const mcv::Mat& img)
    {
        const std::size_t rows = img.rows();
        const std::size_t cols = img.cols();
        if (img.depth() != mcv::Mat::DEPTH_8U)
        {
            throw std::invalid_argument(
                "Only 8-bit images are supported for BMP writing");
        }
        if (img.channels() == 1)
        {
            const std::uint32_t rowStride = bmpRowStride(cols, 8U);
            const std::uint32_t pixelDataSize = rowStride * static_cast<std::uint32_t>(rows);
            constexpr std::uint32_t paletteSize = kBmpPaletteEntries * 4U;
            constexpr std::uint32_t dataOffset = 14U + kBmpInfoHeaderSize + paletteSize;
            const std::uint32_t fileSize = dataOffset + pixelDataSize;

            writeLittleEndian16(output, kBmpMagic);
            writeLittleEndian32(output, fileSize);
            writeLittleEndian16(output, 0);
            writeLittleEndian16(output, 0);
            writeLittleEndian32(output, dataOffset);

            writeLittleEndian32(output, kBmpInfoHeaderSize);
            writeLittleEndian32(output, static_cast<std::uint32_t>(cols));
            writeLittleEndian32(output, static_cast<std::uint32_t>(rows));
            writeLittleEndian16(output, 1);
            writeLittleEndian16(output, 8);
            writeLittleEndian32(output, 0);
            writeLittleEndian32(output, pixelDataSize);
            writeLittleEndian32(output, 2835);
            writeLittleEndian32(output, 2835);
            writeLittleEndian32(output, kBmpPaletteEntries);
            writeLittleEndian32(output, kBmpPaletteEntries);

            for (std::uint32_t i = 0; i < kBmpPaletteEntries; ++i)
            {
                const auto shade = static_cast<std::uint8_t>(i);
                const char entry[4] = {
                    static_cast<char>(shade), static_cast<char>(shade),
                    static_cast<char>(shade), 0
                };
                output.write(entry, 4);
            }

            std::vector<char> rowBuffer(rowStride, 0);
            for (std::size_t row = rows; row-- > 0;)
            {
                std::ranges::fill(rowBuffer, 0);
                for (std::size_t col = 0; col < cols; ++col)
                {
                    rowBuffer[col] = static_cast<char>(img.data()[row * cols + col]);
                }
                output.write(rowBuffer.data(), static_cast<std::streamsize>(rowBuffer.size()));
            }

            return static_cast<bool>(output);
        }

        if (img.channels() != 3)
        {
            throw std::invalid_argument("Only 1-channel or 3-channel images can be written as BMP");
        }

        const std::uint32_t rowStride = bmpRowStride(cols, 24U);
        const std::uint32_t pixelDataSize = rowStride * static_cast<std::uint32_t>(rows);
        constexpr std::uint32_t dataOffset = 54U;
        const std::uint32_t fileSize = dataOffset + pixelDataSize;

        writeLittleEndian16(output, kBmpMagic);
        writeLittleEndian32(output, fileSize);
        writeLittleEndian16(output, 0);
        writeLittleEndian16(output, 0);
        writeLittleEndian32(output, dataOffset);

        writeLittleEndian32(output, kBmpInfoHeaderSize);
        writeLittleEndian32(output, static_cast<std::uint32_t>(cols));
        writeLittleEndian32(output, static_cast<std::uint32_t>(rows));
        writeLittleEndian16(output, 1);
        writeLittleEndian16(output, 24);
        writeLittleEndian32(output, 0);
        writeLittleEndian32(output, pixelDataSize);
        writeLittleEndian32(output, 2835);
        writeLittleEndian32(output, 2835);
        writeLittleEndian32(output, 0);
        writeLittleEndian32(output, 0);

        std::vector<char> rowBuffer(rowStride, 0);
        for (std::size_t row = rows; row-- > 0;)
        {
            std::ranges::fill(rowBuffer, 0);
            for (std::size_t col = 0; col < cols; ++col)
            {
                const std::size_t base = (row * cols + col) * 3U;
                const std::size_t dstBase = col * 3U;
                rowBuffer[dstBase + 0] = static_cast<char>(img.data()[base + 0]);
                rowBuffer[dstBase + 1] = static_cast<char>(img.data()[base + 1]);
                rowBuffer[dstBase + 2] = static_cast<char>(img.data()[base + 2]);
            }
            output.write(rowBuffer.data(), static_cast<std::streamsize>(rowBuffer.size()));
        }

        return static_cast<bool>(output);
    }
} // namespace

namespace mcv
{
    BmpDecoder::BmpDecoder(std::string filename, const int flags) :
        filename_(std::move(filename)), flags_(flags)
    {
    }

    bool BmpDecoder::readHeader()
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

        headerRead_ = readBmpHeader(input,
                                    m_width,
                                    m_height,
                                    bitsPerPixel_,
                                    compression_,
                                    colorsUsed_,
                                    dataOffset_,
                                    infoHeaderSize_);
        return headerRead_;
    }

    bool BmpDecoder::readData(Mat& img)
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

        const bool preserveNative = (flags_ & IMREAD_UNCHANGED) != 0 || (
            (flags_ & IMREAD_ANYCOLOR) != 0 && (flags_ &
                IMREAD_COLOR_BGR) == 0);
        const std::size_t outChannels = flags_ == IMREAD_GRAYSCALE
                                            ? 1U
                                            : preserveNative
                                            ? (bitsPerPixel_ <= 8U ? 1U : 3U)
                                            : 3U;
        const Mat::Depth outDepth = preserveNative && bitsPerPixel_ == 16U
                                        ? Mat::DEPTH_16U
                                        : Mat::DEPTH_8U;

        decodeBmpPixels(input,
                        img,
                        m_width,
                        m_height,
                        bitsPerPixel_,
                        compression_,
                        colorsUsed_,
                        dataOffset_,
                        infoHeaderSize_,
                        outChannels,
                        outDepth);
        return true;
    }

    void BmpDecoder::close()
    {
    }

    BmpEncoder::BmpEncoder(std::string filename) :
        filename_(std::move(filename))
    {
    }

    bool BmpEncoder::write(const Mat& img, const std::vector<int>& params) const
    {
        (void)params;

        if (img.empty())
        {
            throw std::invalid_argument("Cannot save an empty image");
        }

        std::ofstream output(filename_, std::ios::binary);
        if (!output)
        {
            throw std::runtime_error("Failed to create output image: " + filename_);
        }

        return writeBmpImpl(output, img);
    }
} // namespace mcv
