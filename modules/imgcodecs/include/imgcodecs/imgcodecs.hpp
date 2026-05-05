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

    Mat imread(const std::string& filename, int flags = IMREAD_COLOR_BGR);
    bool imwrite(const std::string& filename,
                 const Mat& img,
                 const std::vector<int>& params = std::vector<int>());
} // namespace mcv
