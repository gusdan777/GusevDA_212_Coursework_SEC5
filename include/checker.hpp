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

int checkIncludes(std::string folderPath,
                  std::string allowedFilePath,
                  std::ostream& out,
                  std::ostream& err);

std::vector<std::string> findCppFiles(std::string folderPath);

std::vector<IncludeInfo> findForbiddenIncludes(
    std::vector<IncludeInfo> includes,
    std::vector<IncludeInfo> allowed);
