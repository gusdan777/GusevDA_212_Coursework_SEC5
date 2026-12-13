#pragma once

#include <string>

struct IncludeInfo {
    std::string name;
    bool isSystem;
    bool isMacro;
    int line;
};
