#pragma once

#include <string>
#include <vector>

#include "include_types.hpp"

bool isMacroName(std::string name);

std::string trim(std::string s);

bool isGoodName(std::string s);

std::string removeComments(std::string line, bool& inBlockComment);

bool parseIncludeLine(std::string line, IncludeInfo& result);

std::vector<IncludeInfo> findIncludesInFile(std::string filePath);
