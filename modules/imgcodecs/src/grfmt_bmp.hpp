#pragma once

#include "grfmt_base.hpp"

#include "core/mat.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace mcv
{
    enum BmpCompression
    {
        BMP_RGB = 0,
        BMP_RLE8 = 1,
        BMP_RLE4 = 2,
        BMP_BITFIELDS = 3
    };

    class BmpDecoder final : public BaseImageDecoder
    {
    public:
        BmpDecoder(std::string filename, int flags);

        bool readHeader() override;
        bool readData(Mat& img) override;
        void close() override;

    private:
        std::string filename_;
        int flags_{0};
        bool headerRead_{false};
        std::uint16_t bitsPerPixel_{0};
        std::uint32_t compression_{0};
        std::uint32_t colorsUsed_{0};
        std::uint32_t dataOffset_{0};
        std::uint32_t infoHeaderSize_{0};
    };

    class BmpEncoder final : public BaseImageEncoder
    {
    public:
        explicit BmpEncoder(std::string filename);

        [[nodiscard]] bool write(const Mat& img,
                                 const std::vector<int>& params) const override;

    private:
        std::string filename_;
    };
} // namespace mcv
