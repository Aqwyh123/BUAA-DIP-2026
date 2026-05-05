#include "imgcodecs/imgcodecs.hpp"

#include <cassert>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
    void writeBinarySample(std::ofstream& out, const std::uint16_t value)
    {
        out.put(static_cast<char>(value >> 8U & 0xFFU));
        out.put(static_cast<char>(value & 0xFFU));
    }

    void writeP1(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P1\n2 2\n0 1\n1 0\n";
    }

    void writeP4(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P4\n2 2\n";
        out.put(0x40U);
        out.put(static_cast<char>(0x80U));
    }

    void writeP2(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P2\n2 2\n1023\n0 341\n682 1023\n";
    }

    void writeP5(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P5\n2 2\n1023\n";
        writeBinarySample(out, 0);
        writeBinarySample(out, 341);
        writeBinarySample(out, 682);
        writeBinarySample(out, 1023);
    }

    void writeP5Native16(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P5\n2 2\n1023\n";
        writeBinarySample(out, 0);
        writeBinarySample(out, 341);
        writeBinarySample(out, 682);
        writeBinarySample(out, 1023);
    }

    void writeP3(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P3\n2 1\n255\n255 0 0  0 255 0\n";
    }

    void writeP6(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P6\n2 1\n255\n";
        constexpr char pixels[] = {
            static_cast<char>(255), static_cast<char>(0), static_cast<char>(0),
            static_cast<char>(0), static_cast<char>(255), static_cast<char>(0)
        };
        out.write(pixels, sizeof(pixels));
    }

    void writeP6Native16(const std::string& path)
    {
        std::ofstream out(path, std::ios::binary);
        assert(out);
        out << "P6\n2 1\n1023\n";
        writeBinarySample(out, 1023);
        writeBinarySample(out, 0);
        writeBinarySample(out, 0);
        writeBinarySample(out, 0);
        writeBinarySample(out, 1023);
        writeBinarySample(out, 0);
    }
} // namespace

int main()
{
    auto readWord = [](const mcv::Mat& image, const std::size_t pixel, const std::size_t channel)
    {
        const std::size_t base = (pixel * image.channels() + channel) * 2U;
        assert(base + 1U < image.data().size());
        return static_cast<std::uint16_t>(static_cast<std::uint16_t>(image.data()[base + 0]) |
            static_cast<std::uint16_t>(image.data()[base + 1]) <<
            8U);
    };

    const auto tempDir = std::filesystem::temp_directory_path();
    const auto p1Path = (tempDir / "mcv_test_p1.pbm").string();
    const auto p4Path = (tempDir / "mcv_test_p4.pbm").string();
    const auto p2Path = (tempDir / "mcv_test_p2.pgm").string();
    const auto p5Path = (tempDir / "mcv_test_p5.pgm").string();
    const auto p5Native16Path = (tempDir / "mcv_test_p5_native16.pgm").string();
    const auto p3Path = (tempDir / "mcv_test_p3.ppm").string();
    const auto p6Path = (tempDir / "mcv_test_p6.ppm").string();
    const auto p6Native16Path = (tempDir / "mcv_test_p6_native16.ppm").string();
    const auto pbmOutPath = (tempDir / "mcv_test_write.pbm").string();
    const auto pgmOutPath = (tempDir / "mcv_test_write.pgm").string();
    const auto ppmOutPath = (tempDir / "mcv_test_write.ppm").string();
    const auto ppmColorOutPath = (tempDir / "mcv_test_write_color.ppm").string();

    writeP1(p1Path);
    writeP4(p4Path);
    writeP2(p2Path);
    writeP5(p5Path);
    writeP5Native16(p5Native16Path);
    writeP3(p3Path);
    writeP6(p6Path);
    writeP6Native16(p6Native16Path);

    const auto p1 = mcv::imread(p1Path, mcv::IMREAD_GRAYSCALE);
    assert(p1.channels() == 1);
    assert(p1.rows() == 2);
    assert(p1.cols() == 2);
    assert(p1.data()[0] == 255);
    assert(p1.data()[1] == 0);
    assert(p1.data()[2] == 0);
    assert(p1.data()[3] == 255);

    const auto p4 = mcv::imread(p4Path, mcv::IMREAD_GRAYSCALE);
    assert(p4.data() == p1.data());

    const auto p2 = mcv::imread(p2Path, mcv::IMREAD_GRAYSCALE);
    assert(p2.data()[0] == 0);
    assert(p2.data()[1] == 85);
    assert(p2.data()[2] == 170);
    assert(p2.data()[3] == 255);

    const auto p5 = mcv::imread(p5Path, mcv::IMREAD_GRAYSCALE);
    assert(p5.data() == p2.data());

    const auto p5AnyDepth = mcv::imread(p5Native16Path, mcv::IMREAD_ANYDEPTH);
    assert(p5AnyDepth.channels() == 1);
    assert(p5AnyDepth.depth() == mcv::Mat::DEPTH_16U);
    assert(p5AnyDepth.at<std::uint16_t>(0, 0) == 0);
    assert(p5AnyDepth.at<std::uint16_t>(0, 1) == 341);
    assert(p5AnyDepth.at<std::uint16_t>(1, 0) == 682);
    assert(p5AnyDepth.at<std::uint16_t>(1, 1) == 1023);

    const auto p3 = mcv::imread(p3Path, mcv::IMREAD_GRAYSCALE);
    assert(p3.rows() == 1);
    assert(p3.cols() == 2);
    assert(p3.data()[0] == 76);
    assert(p3.data()[1] == 150);

    const auto p3Default = mcv::imread(p3Path);
    assert(p3Default.channels() == 3);
    assert(p3Default.data()[0] == 0 && p3Default.data()[1] == 0 && p3Default.data()[2] == 255);
    assert(p3Default.data()[3] == 0 && p3Default.data()[4] == 255 && p3Default.data()[5] == 0);

    const auto p6Color = mcv::imread(p6Path, mcv::IMREAD_COLOR_BGR);
    assert(p6Color.channels() == 3);
    assert(p6Color.rows() == 1);
    assert(p6Color.cols() == 2);
    assert(p6Color.data()[0] == 0 && p6Color.data()[1] == 0 && p6Color.data()[2] == 255);
    assert(p6Color.data()[3] == 0 && p6Color.data()[4] == 255 && p6Color.data()[5] == 0);

    const auto p6 = mcv::imread(p6Path, mcv::IMREAD_GRAYSCALE);
    assert(p6.data() == p3.data());

    const auto p6AnyDepth = mcv::imread(p6Native16Path, mcv::IMREAD_ANYDEPTH);
    assert(p6AnyDepth.channels() == 3);
    assert(p6AnyDepth.depth() == mcv::Mat::DEPTH_16U);
    assert(p6AnyDepth.data().size() == 12U);
    assert(readWord(p6AnyDepth, 0, 0) == 0);
    assert(readWord(p6AnyDepth, 0, 1) == 0);
    assert(readWord(p6AnyDepth, 0, 2) == 1023);

    mcv::Mat image(2, 2);
    image.data() = {
        0, 127,
        128, 255
    };

    assert(mcv::imwrite(pgmOutPath, image));
    const auto pgmRoundTrip = mcv::imread(pgmOutPath, mcv::IMREAD_GRAYSCALE);
    assert(pgmRoundTrip.data() == image.data());

    mcv::Mat image16(1, 2, 1, mcv::Mat::DEPTH_16U);
    image16.set<std::uint16_t>(0, 0, 0);
    image16.set<std::uint16_t>(0, 1, 1023);
    assert(mcv::imwrite(pgmOutPath, image16));
    const auto pgm16RoundTrip = mcv::imread(pgmOutPath, mcv::IMREAD_ANYDEPTH);
    assert(pgm16RoundTrip.depth() == mcv::Mat::DEPTH_16U);
    assert(pgm16RoundTrip.at<std::uint16_t>(0, 0) == 0);
    assert(pgm16RoundTrip.at<std::uint16_t>(0, 1) == 1023);

    assert(mcv::imwrite(ppmOutPath, image));

    mcv::Mat colorImage(1, 2, 3);
    colorImage.data() = {
        0, 0, 255,
        0, 255, 0
    };

    assert(mcv::imwrite(ppmColorOutPath, colorImage));
    const auto ppmColorRoundTrip = mcv::imread(ppmColorOutPath, mcv::IMREAD_COLOR_BGR);
    assert(ppmColorRoundTrip.channels() == 3);
    assert(ppmColorRoundTrip.data() == colorImage.data());
    const auto ppmRoundTrip = mcv::imread(ppmOutPath, mcv::IMREAD_GRAYSCALE);
    assert(ppmRoundTrip.data() == image.data());

    assert(mcv::imwrite(pbmOutPath, image));
    const auto pbmRoundTrip = mcv::imread(pbmOutPath, mcv::IMREAD_GRAYSCALE);
    assert(pbmRoundTrip.data()[0] == 0);
    assert(pbmRoundTrip.data()[1] == 0);
    assert(pbmRoundTrip.data()[2] == 255);
    assert(pbmRoundTrip.data()[3] == 255);

    std::filesystem::remove(p1Path);
    std::filesystem::remove(p4Path);
    std::filesystem::remove(p2Path);
    std::filesystem::remove(p5Path);
    std::filesystem::remove(p5Native16Path);
    std::filesystem::remove(p3Path);
    std::filesystem::remove(p6Path);
    std::filesystem::remove(p6Native16Path);
    std::filesystem::remove(pbmOutPath);
    std::filesystem::remove(pgmOutPath);
    std::filesystem::remove(ppmOutPath);
    std::filesystem::remove(ppmColorOutPath);

    std::cout << "PNM tests passed.\n";
    return 0;
}


