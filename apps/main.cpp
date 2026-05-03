#include "core/arithm.hpp"
#include "imgcodecs/imgcodecs.hpp"
#include "imgproc/imgproc.hpp"

#include <exception>
#include <iostream>
#include <string>

namespace {
void printUsage()
{
    std::cout
        << "Usage:\n"
        << "  mcv open <input.{pbm|pgm|ppm}>\n"
        << "  mcv equalize <input> <output.{pbm|pgm|ppm}>\n"
        << "  mcv linear <input> <output.{pbm|pgm|ppm}> <alpha> <beta>\n"
        << "  mcv stretch <input> <output.{pbm|pgm|ppm}> [outLow outHigh]\n";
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

        if (cmd == "open")
        {
            std::cout << "Opened image: " << inputPath << "\n"
                      << "  rows: " << image.rows() << "\n"
                      << "  cols: " << image.cols() << "\n"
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
                           static_cast<double>(outLow),
                           static_cast<double>(outHigh),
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
