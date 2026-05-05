#include "core/mat.hpp"
#include "imgcodecs/imgcodecs.hpp"
#include "imgproc/imgproc.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

int main()
{
    {
        mcv::Mat image(1, 4);
        image.data() = {0, 64, 128, 255};

        mcv::Mat output;
        image.convertTo(output, -1, 1.0, 10.0);
        assert(output.data()[0] == 10);
        assert(output.data()[1] == 74);
        assert(output.data()[2] == 138);
        assert(output.data()[3] == 255);
    }

    {
        mcv::Mat image(1, 5);
        image.data() = {10, 20, 30, 40, 50};

        mcv::Mat output;
        mcv::normalize(image, output, 0.0, 200.0, mcv::NORM_MINMAX);
        assert(output.data()[0] == 0);
        assert(output.data()[1] == 50);
        assert(output.data()[2] == 100);
        assert(output.data()[3] == 150);
        assert(output.data()[4] == 200);
    }

    {
        mcv::Mat image(2, 4);
        image.data() = {20, 20, 30, 30, 40, 40, 50, 50};

        mcv::Mat output;
        mcv::equalizeHist(image, output);
        const auto minIt = std::ranges::min_element(output.data());
        const auto maxIt = std::ranges::max_element(output.data());

        assert(*minIt == 0);
        assert(*maxIt == 255);
    }

    {
        mcv::Mat image(4, 4);
        image.data() = {
            10, 10, 10, 10,
            10, 10, 10, 10,
            10, 10, 10, 10,
            10, 10, 10, 10
        };

        mcv::Mat spectrum;
        mcv::dft(image, spectrum);

        {
            mcv::Mat image16(2, 2, 1, mcv::Mat::DEPTH_16U);
            image16.set<std::uint16_t>(0, 0, 0);
            image16.set<std::uint16_t>(0, 1, 128);
            image16.set<std::uint16_t>(1, 0, 256);
            image16.set<std::uint16_t>(1, 1, 512);

            mcv::Mat spectrum16;
            mcv::dft(image16, spectrum16);
            assert(spectrum16.rows() == 2);
            assert(spectrum16.cols() == 2);

            mcv::Mat coefficients;
            mcv::dct(image16, coefficients);
            assert(coefficients.rows() == 2);
            assert(coefficients.cols() == 2);
        }
        assert(spectrum.rows() == 4);
        assert(spectrum.cols() == 4);
        assert(spectrum.channels() == 2);
        assert(spectrum.depth() == mcv::Mat::DEPTH_32F);

        for (std::size_t r = 0; r < 4; ++r)
            for (std::size_t c = 0; c < 4; ++c)
            {
                float real, imag;
                const std::size_t base = (r * 4 + c) * 2 * sizeof(float);
                std::memcpy(&real, &spectrum.data()[base], sizeof(float));
                std::memcpy(&imag, &spectrum.data()[base + sizeof(float)], sizeof(float));
                if (r == 0 && c == 0)
                {
                    assert(std::abs(real - 160.0F) < 0.01F);
                    assert(std::abs(imag) < 0.01F);
                }
                else
                {
                    assert(std::abs(real) < 0.01F);
                    assert(std::abs(imag) < 0.01F);
                }
            }

        mcv::Mat coefficients;
        mcv::dct(image, coefficients);
        assert(coefficients.rows() == 4);
        assert(coefficients.cols() == 4);
        assert(coefficients.channels() == 1);
        assert(coefficients.depth() == mcv::Mat::DEPTH_32F);
        const auto dc = coefficients.at<float>(0, 0);

        for (std::size_t r = 0; r < 4; ++r)
            for (std::size_t c = 0; c < 4; ++c)
                if (r != 0 || c != 0)
                    assert(std::abs(coefficients.at<float>(r, c)) < 0.01F * std::abs(dc));
    }

    {
        const mcv::Mat empty;

        bool dftThrew = false;
        try
        {
            mcv::Mat output;
            mcv::dft(empty, output);
        }
        catch (const std::invalid_argument&)
        {
            dftThrew = true;
        }
        assert(dftThrew);

        bool dctThrew = false;
        try
        {
            mcv::Mat output;
            mcv::dct(empty, output);
        }
        catch (const std::invalid_argument&)
        {
            dctThrew = true;
        }
        assert(dctThrew);
    }

    {
        mcv::Mat image(1, 4);
        image.data() = {60, 80, 100, 120};

        mcv::Mat output;
        mcv::normalize(image, output, 0.0, 255.0, mcv::NORM_MINMAX);
        assert(output.data().front() == 0);
        assert(output.data().back() == 255);
    }

    {
        const auto tempDir = std::filesystem::temp_directory_path();

        const auto pbmPath = (tempDir / "mcv_pbm_test.pbm").string();
        const auto pgmPath = (tempDir / "mcv_pgm_test.pgm").string();
        const auto ppmPath = (tempDir / "mcv_ppm_test.ppm").string();

        {
            std::ofstream pbmOut(pbmPath, std::ios::binary);
            pbmOut << "P1\n2 2\n0 1\n1 0\n";
        }

        {
            std::ofstream ppmOut(ppmPath, std::ios::binary);
            ppmOut << "P3\n2 1\n255\n255 0 0  0 255 0\n";
        }

        const auto pbmImage = mcv::imread(pbmPath, mcv::IMREAD_GRAYSCALE);
        assert(pbmImage.rows() == 2);
        assert(pbmImage.cols() == 2);
        assert(pbmImage.data()[0] == 255);
        assert(pbmImage.data()[1] == 0);

        const auto ppmImage = mcv::imread(ppmPath, mcv::IMREAD_GRAYSCALE);
        assert(ppmImage.rows() == 1);
        assert(ppmImage.cols() == 2);
        assert(ppmImage.data()[0] == 76);
        assert(ppmImage.data()[1] == 150);

        mcv::Mat image(2, 2);
        image.data() = {0, 127, 200, 255};

        mcv::imwrite(pgmPath, image);
        const auto pgmImage = mcv::imread(pgmPath, mcv::IMREAD_GRAYSCALE);
        assert(pgmImage.rows() == 2);
        assert(pgmImage.cols() == 2);
        assert(pgmImage.data() == image.data());

        mcv::imwrite(pbmPath, image);
        const auto pbmRoundTrip = mcv::imread(pbmPath, mcv::IMREAD_GRAYSCALE);
        assert(pbmRoundTrip.data()[0] == 0);
        assert(pbmRoundTrip.data()[1] == 0);
        assert(pbmRoundTrip.data()[2] == 255);
        assert(pbmRoundTrip.data()[3] == 255);

        mcv::imwrite(ppmPath, image);
        const auto ppmRoundTrip = mcv::imread(ppmPath, mcv::IMREAD_GRAYSCALE);
        assert(ppmRoundTrip.rows() == 2);
        assert(ppmRoundTrip.cols() == 2);
        assert(ppmRoundTrip.data() == image.data());

        std::filesystem::remove(pbmPath);
        std::filesystem::remove(pgmPath);
        std::filesystem::remove(ppmPath);
    }

    std::cout << "All CV tests passed.\n";
    return 0;
}
