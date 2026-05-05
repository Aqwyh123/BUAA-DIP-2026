#include "imgcodecs/imgcodecs.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
    void write16(std::ofstream& out, const std::uint16_t value)
    {
        const char bytes[2] = {
            static_cast<char>(value & 0xFFU),
            static_cast<char>(value >> 8U & 0xFFU)
        };
        out.write(bytes, 2);
    }

    void write32(std::ofstream& out, const std::uint32_t value)
    {
        const char bytes[4] = {
            static_cast<char>(value & 0xFFU),
            static_cast<char>(value >> 8U & 0xFFU),
            static_cast<char>(value >> 16U & 0xFFU),
            static_cast<char>(value >> 24U & 0xFFU)
        };
        out.write(bytes, 4);
    }

    [[maybe_unused]] std::uint8_t grayFromBgr(const std::uint8_t b,
                                              const std::uint8_t g,
                                              const std::uint8_t r)
    {
        const int gray = static_cast<int>(std::lround(0.114 * static_cast<double>(b) +
            0.587 * static_cast<double>(g) +
            0.299 * static_cast<double>(r)));
        return static_cast<std::uint8_t>(std::clamp(gray, 0, 255));
    }

    void writeBmp24(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);

        constexpr std::uint32_t width = 2;
        constexpr std::uint32_t height = 2;
        constexpr std::uint32_t rowStride = 8;
        constexpr std::uint32_t dataOffset = 54;
        constexpr std::uint32_t fileSize = dataOffset + rowStride * height;

        write16(out, 0x4D42);
        write32(out, fileSize);
        write16(out, 0);
        write16(out, 0);
        write32(out, dataOffset);

        write32(out, 40);
        write32(out, width);
        write32(out, height);
        write16(out, 1);
        write16(out, 24);
        write32(out, 0);
        write32(out, rowStride * height);
        write32(out, 2835);
        write32(out, 2835);
        write32(out, 0);
        write32(out, 0);

        constexpr char bottom[rowStride] = {
            static_cast<char>(255), static_cast<char>(0), static_cast<char>(0),
            static_cast<char>(255), static_cast<char>(255), static_cast<char>(255),
            0, 0
        };
        out.write(bottom, rowStride);

        constexpr char top[rowStride] = {
            static_cast<char>(0), static_cast<char>(0), static_cast<char>(255),
            static_cast<char>(0), static_cast<char>(255), static_cast<char>(0),
            0, 0
        };
        out.write(top, rowStride);
    }
} // namespace

int main()
{
    const auto tempDir = std::filesystem::temp_directory_path();
    const auto grayBmpPath = (tempDir / "mcv_gray_roundtrip.bmp").string();
    const auto rgbBmpPath = (tempDir / "mcv_rgb_manual.bmp").string();
    const auto rgbRoundTripPath = (tempDir / "mcv_rgb_roundtrip.bmp").string();

    {
        mcv::Mat src(3, 4);
        src.data() = {
            0, 32, 64, 96,
            128, 160, 192, 224,
            12, 34, 56, 78
        };

        const bool saved = mcv::imwrite(grayBmpPath, src);
        assert(saved);

        const mcv::Mat dst = mcv::imread(grayBmpPath, mcv::IMREAD_GRAYSCALE);
        assert(dst.rows() == src.rows());
        assert(dst.cols() == src.cols());
        assert(dst.data() == src.data());

        const mcv::Mat dstColor = mcv::imread(grayBmpPath, mcv::IMREAD_COLOR_BGR);
        assert(dstColor.channels() == 3);
        assert(dstColor.rows() == src.rows());
        assert(dstColor.cols() == src.cols());
        for (std::size_t i = 0; i < src.size(); ++i)
        {
            assert(dstColor.data()[i * 3U + 0] == src.data()[i]);
            assert(dstColor.data()[i * 3U + 1] == src.data()[i]);
            assert(dstColor.data()[i * 3U + 2] == src.data()[i]);
        }
    }

    {
        writeBmp24(rgbBmpPath);
        const mcv::Mat dst = mcv::imread(rgbBmpPath, mcv::IMREAD_COLOR_BGR);
        assert(dst.channels() == 3);
        assert(dst.rows() == 2);
        assert(dst.cols() == 2);
        assert(dst.data()[0] == 0 && dst.data()[1] == 0 && dst.data()[2] == 255);
        assert(dst.data()[3] == 0 && dst.data()[4] == 255 && dst.data()[5] == 0);
        assert(dst.data()[6] == 255 && dst.data()[7] == 0 && dst.data()[8] == 0);
        assert(dst.data()[9] == 255 && dst.data()[10] == 255 && dst.data()[11] == 255);

        const mcv::Mat dstGray = mcv::imread(rgbBmpPath, mcv::IMREAD_GRAYSCALE);
        assert(dstGray.channels() == 1);
        assert(dstGray.data()[0] == grayFromBgr(0, 0, 255));
        assert(dstGray.data()[1] == grayFromBgr(0, 255, 0));
        assert(dstGray.data()[2] == grayFromBgr(255, 0, 0));
        assert(dstGray.data()[3] == grayFromBgr(255, 255, 255));
    }

    {
        mcv::Mat src(2, 2, 3);
        src.data() = {
            0, 0, 255,
            0, 255, 0,
            255, 0, 0,
            255, 255, 255
        };

        const bool saved = mcv::imwrite(rgbRoundTripPath, src);
        assert(saved);

        const mcv::Mat dst = mcv::imread(rgbRoundTripPath, mcv::IMREAD_COLOR_BGR);
        assert(dst.channels() == 3);
        assert(dst.data() == src.data());
    }

    std::filesystem::remove(grayBmpPath);
    std::filesystem::remove(rgbBmpPath);
    std::filesystem::remove(rgbRoundTripPath);

    std::cout << "BMP tests passed.\n";
    return 0;
}

