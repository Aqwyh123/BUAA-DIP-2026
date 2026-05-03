#include "core/mat.hpp"
#include "core/arithm.hpp"
#include "imgcodecs/imgcodecs.hpp"
#include "imgproc/imgproc.hpp"

#include <algorithm>
#include <cassert>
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
