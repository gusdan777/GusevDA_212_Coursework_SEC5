#pragma once

#include <string>
#include <vector>

#include "include_types.hpp"

bool readAllowedList(
    std::string filePath,
    std::vector<IncludeInfo>& allowed,
    std::vector<std::string>& unrecognized);
