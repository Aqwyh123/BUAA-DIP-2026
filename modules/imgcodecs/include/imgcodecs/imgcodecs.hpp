#pragma once

#include "core/mat.hpp"

#include <string>
#include <vector>

namespace mcv
{
    enum ImreadModes
    {
        IMREAD_GRAYSCALE = 0,
        IMREAD_COLOR_BGR = 1,
        IMREAD_COLOR = IMREAD_COLOR_BGR,
        IMREAD_ANYDEPTH = 2,
        IMREAD_ANYCOLOR = 4,
        IMREAD_UNCHANGED = 8
    };

    enum ImwriteJPEGFlags
    {
        IMWRITE_JPEG_QUALITY = 1,
        IMWRITE_JPEG_PROGRESSIVE = 2,
        IMWRITE_JPEG_OPTIMIZE = 3
    };

    Mat imread(const std::string& filename, int flags = IMREAD_COLOR_BGR);
    bool imwrite(const std::string& filename,
                 const Mat& img,
                 const std::vector<int>& params = std::vector<int>());
    bool imencode(const std::string& ext,
                  const Mat& img,
                  std::vector<std::uint8_t>& buf,
                  const std::vector<int>& params = std::vector<int>());
} // namespace mcv
