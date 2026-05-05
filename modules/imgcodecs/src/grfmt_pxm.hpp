#pragma once

#include "grfmt_base.hpp"

#include "core/mat.hpp"

#include <ios>
#include <string>
#include <vector>

namespace mcv
{
    enum PxMMode
    {
        PXM_TYPE_AUTO = 0,
        PXM_TYPE_PBM = 1,
        PXM_TYPE_PGM = 2,
        PXM_TYPE_PPM = 3
    };

    class PxMDecoder final : public BaseImageDecoder
    {
    public:
        PxMDecoder(std::string filename, int flags);

        bool readHeader() override;
        bool readData(Mat& img) override;
        void close() override;

    private:
        std::string filename_;
        int flags_{0};
        bool headerRead_{false};
        PxMMode mode_{PXM_TYPE_AUTO};
        bool binary_{false};
        std::size_t cols_{0};
        std::size_t rows_{0};
        int maxValue_{1};
        std::streampos dataPos_{};
    };

    class PxMEncoder final : public BaseImageEncoder
    {
    public:
        PxMEncoder(PxMMode mode, std::string filename);

        [[nodiscard]] bool write(const Mat& img,
                                 const std::vector<int>& params) const override;

    private:
        PxMMode mode_{PXM_TYPE_AUTO};
        std::string filename_;
    };
} // namespace mcv



