#pragma once

#include "core/mat.hpp"

#include <string>
#include <vector>

namespace mcv {
enum ImreadModes
{
    IMREAD_GRAYSCALE = 0,
    IMREAD_COLOR_BGR = 1
};

Mat imread(const std::string& filename, int flags = IMREAD_COLOR_BGR);
bool imwrite(const std::string& filename,
             const Mat& img,
             const std::vector<int>& params = std::vector<int>());
} // namespace mcv