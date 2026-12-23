#pragma once

#include <string>
#include <vector>

#include "include_types.hpp"

bool isMacroName(const std::string& name);

std::string trim(const std::string& s);

bool isGoodName(const std::string& s);

std::string removeComments(const std::string& line, bool& inBlockComment);

bool parseIncludeLine(const std::string& line, IncludeInfo& result);

std::vector<IncludeInfo> findIncludesInFile(const std::string& filePath);
