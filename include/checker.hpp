#pragma once

#include <iostream>
#include <string>
#include <vector>

#include "include_types.hpp"

enum ExitCode {
    Success = 0,
    ForbiddenIncludes = 1,
    AllowedFileError = 2,
    EmptyFolder = 3,
    SourceFileError = 4
};

int checkIncludes(const std::string& folderPath,
                  const std::string& allowedFilePath,
                  std::ostream& out,
                  std::ostream& err);

std::vector<std::string> findCppFiles(const std::string& folderPath);

std::vector<IncludeInfo> findForbiddenIncludes(
    const std::vector<IncludeInfo>& includes,
    const std::vector<IncludeInfo>& allowed);
