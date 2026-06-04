#include "imgcodecs/imgcodecs.hpp"

#include "grfmts.hpp"

#include <cctype>
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
    std::string lowercaseExt(const std::string& imagePath)
    {
        std::string ext = std::filesystem::path(imagePath).extension().string();
        for (char& ch : ext)
        {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return ext;
    }

    using DecodeFn = std::function<mcv::Mat(const std::string &, int)>;
    using EncodeFn = std::function<bool(const std::string &, const mcv::Mat &, const std::vector<int> &)>;

    struct DecoderEntry
    {
        std::array<char, 2> signature{};
        DecodeFn decode;
    };

    struct EncoderEntry
    {
        std::string_view ext;
        EncodeFn encode;
    };

    const std::array<DecoderEntry, 2>& decoderRegistry()
    {
        static const std::array entries = {
            DecoderEntry{
                {'B', 'M'},
                [](const std::string& filename, const int flags)
                {
                    mcv::BmpDecoder decoder(filename, flags);
                    mcv::Mat image;
                    return decoder.readData(image) ? image : mcv::Mat();
                }
            },
            DecoderEntry{
                {'P', '\0'},
                [](const std::string& filename, const int flags)
                {
                    mcv::PxMDecoder decoder(filename, flags);
                    mcv::Mat image;
                    return decoder.readData(image) ? image : mcv::Mat();
                }
            }
        };
        return entries;
    }

    const std::array<EncoderEntry, 7>& encoderRegistry()
    {
        static const std::array entries = {
            EncoderEntry{
                ".bmp",
                [](const std::string& filename, const mcv::Mat& image, const std::vector<int>& params)
                {
                    const mcv::BmpEncoder encoder(filename);
                    return encoder.write(image, params);
                }
            },
            EncoderEntry{
                ".jpg",
                [](const std::string& filename, const mcv::Mat& image, const std::vector<int>& params)
                {
                    return mcv::JpegEncoder(filename).write(image, params);
                }
            },
            EncoderEntry{
                ".jpeg",
                [](const std::string& filename, const mcv::Mat& image, const std::vector<int>& params)
                {
                    return mcv::JpegEncoder(filename).write(image, params);
                }
            },
            EncoderEntry{
                ".pbm",
                [](const std::string& filename, const mcv::Mat& image, const std::vector<int>& params)
                {
                    return mcv::PxMEncoder(mcv::PXM_TYPE_PBM, filename).write(image, params);
                }
            },
            EncoderEntry{
                ".ppm",
                [](const std::string& filename, const mcv::Mat& image, const std::vector<int>& params)
                {
                    return mcv::PxMEncoder(mcv::PXM_TYPE_PPM, filename).write(image, params);
                }
            },
            EncoderEntry{
                ".pgm",
                [](const std::string& filename, const mcv::Mat& image, const std::vector<int>& params)
                {
                    return mcv::PxMEncoder(mcv::PXM_TYPE_PGM, filename).write(image, params);
                }
            },
            EncoderEntry{
                ".pnm",
                [](const std::string& filename, const mcv::Mat& image, const std::vector<int>& params)
                {
                    return mcv::PxMEncoder(mcv::PXM_TYPE_AUTO, filename).write(image, params);
                }
            }
        };
        return entries;
    }
} // namespace

namespace mcv
{
    Mat imread(const std::string& filename, const int flags)
    {
        if (flags < 0)
        {
            throw std::invalid_argument("Unsupported imread flag");
        }

        try
        {
            if (std::ifstream sniff(filename, std::ios::binary); sniff)
            {
                char magic[2] = {};
                if (sniff.read(magic, 2))
                {
                    for (const auto& [sig, decodeFn] : decoderRegistry())
                    {
                        if (sig[0] == 'P')
                        {
                            if (magic[0] == 'P' && magic[1] >= '1' && magic[1] <= '6')
                            {
                                return decodeFn(filename, flags);
                            }
                        }
                        else if (magic[0] == sig[0] && magic[1] == sig[1])
                        {
                            return decodeFn(filename, flags);
                        }
                    }
                }
            }
        }
        catch (const std::exception&)
        {
        }

        return {};
    }

    bool imwrite(const std::string& filename, const Mat& img, const std::vector<int>& params)
    {
        if (img.empty())
        {
            return false;
        }

        try
        {
            const std::string ext = lowercaseExt(filename);
            for (const auto& [encExt, encodeFn] : encoderRegistry())
            {
                if (ext == encExt)
                {
                    return encodeFn(filename, img, params);
                }
            }
        }
        catch (const std::exception&)
        {
        }

        return false;
    }

    bool imencode(const std::string& ext,
                  const Mat& img,
                  std::vector<std::uint8_t>& buf,
                  const std::vector<int>& params)
    {
        if (img.empty())
            return false;

        try
        {
            std::string lower = ext;
            for (char& ch : lower)
                ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            if (lower == ".jpg" || lower == ".jpeg")
                return JpegEncoder::encode(img, params, buf);
        }
        catch (const std::exception&)
        {
        }

        return false;
    }
} // namespace mcv
