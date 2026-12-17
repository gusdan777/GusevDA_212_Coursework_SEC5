#include "checker.hpp"

#include <cctype>
#include <exception>
#include <filesystem>
#include <stdexcept>
#include <vector>

#include "allowed_list.hpp"
#include "parser.hpp"

using namespace std;
namespace fs = std::filesystem;

vector<string> findCppFiles(const string& folderPath) {
    vector<string> files;

    fs::path root = fs::u8path(folderPath);

    if (!fs::exists(root) || !fs::is_directory(root)) {
        throw runtime_error("Указанный путь не существует или не является папкой: " + folderPath);
    }

    for (const auto& entry : fs::recursive_directory_iterator(root)) {
        string ext = entry.path().extension().u8string();
        for (char& c : ext) c = (char)tolower((unsigned char)c);
        if (entry.is_regular_file() && ext == ".cpp") {
            files.push_back(entry.path().u8string());
        }
    }

    return files;
}

static bool isAllowed(const IncludeInfo& include, const vector<IncludeInfo>& allowed) {
    for (const IncludeInfo& a : allowed) {
        if (a.name == include.name &&
            a.isSystem == include.isSystem &&
            a.isMacro == include.isMacro) {
            return true;
        }
    }
    return false;
}

vector<IncludeInfo> findForbiddenIncludes(
    const vector<IncludeInfo>& includes,
    const vector<IncludeInfo>& allowed) {
    vector<IncludeInfo> forbidden;
    forbidden.reserve(includes.size());

    for (const IncludeInfo& inc : includes) {
        if (!isAllowed(inc, allowed)) {
            forbidden.push_back(inc);
        }
    }

    return forbidden;
}

int checkIncludes(const string& folderPath,
                  const string& allowedFilePath,
                  ostream& out,
                  ostream& err) {
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;
    if (!readAllowedList(allowedFilePath, allowed, unrecognized)) {
        err << "Ошибка: не удалось открыть файл со списком разрешённых includes (или прочитать его): "
            << allowedFilePath << endl;
        return AllowedFileError;
    }
    if (!unrecognized.empty()) {
        err << "Предупреждение: не распознаны записи в списке разрешённых includes:" << endl;
        for (const string& line : unrecognized) {
            err << "  " << line << endl;
        }
    }

    try {
        vector<string> files = findCppFiles(folderPath);
        if (files.empty()) {
            err << "Ошибка: в папке \"" << folderPath << "\" не найдено .cpp файлов" << endl;
            return EmptyFolder;
        }

        int forbiddenCount = 0;

        for (const string& f : files) {
            vector<IncludeInfo> includes = findIncludesInFile(f);
            vector<IncludeInfo> forbidden = findForbiddenIncludes(includes, allowed);

            if (!forbidden.empty()) {
                out << "Предупреждение: в файле \"" << f
                    << "\" найдены запрещённые include:" << endl;
            }
            for (const IncludeInfo& inc : forbidden) {
                out << "  " << inc.line << ": ";
                if (inc.isMacro) {
                    out << inc.name << endl;
                } else if (inc.isSystem) {
                    out << "<" << inc.name << ">" << endl;
                } else {
                    out << "\"" << inc.name << "\"" << endl;
                }
                forbiddenCount++;
            }
        }

        if (forbiddenCount > 0) {
            return ForbiddenIncludes;
        }
        return Success;
    } catch (const exception& e) {
        err << "Ошибка: " << e.what() << endl;
        return SourceFileError;
    }
}
