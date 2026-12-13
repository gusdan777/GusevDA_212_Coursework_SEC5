#include "allowed_list.hpp"

#include <cctype>
#include <filesystem>
#include <fstream>

#include "parser.hpp"

using namespace std;
namespace fs = std::filesystem;

static string trim(const string& s) {
    size_t begin = 0;
    while (begin < s.size() && (s[begin] == ' ' || s[begin] == '\t' || s[begin] == '\r')) {
        begin++;
    }

    size_t end = s.size();
    while (end > begin && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        end--;
    }

    return s.substr(begin, end - begin);
}

static bool isGoodName(const string& s) {
    if (s.empty()) {
        return false;
    }
    for (char c : s) {
        if (!(isalnum((unsigned char)c) || c == '_' || c == '.' ||
              c == '/' || c == '+' || c == '-')) {
            return false;
        }
    }
    return true;
}

static bool parseAllowedLine(const string& rawLine, IncludeInfo& result) {
    string line = trim(rawLine);

    if (line.empty()) {
        return false;
    }

    IncludeInfo info{};
    if (parseIncludeLine(line, info)) {
        result = info;
        return true;
    }

    if (line.size() >= 2 &&
        ((line[0] == '<' && line.back() == '>') ||
         (line[0] == '"' && line.back() == '"'))) {
        string name = trim(line.substr(1, line.size() - 2));
        if (!isGoodName(name)) {
            return false;
        }
        result = {name, line[0] == '<', false, 0};
        return true;
    }

    return false;
}

bool readAllowedList(
    const string& filePath,
    vector<IncludeInfo>& allowed,
    vector<string>& unrecognized) {
    ifstream file(fs::u8path(filePath));
    if (!file.is_open()) {
        return false;
    }

    string line;
    bool firstLine = true;
    bool inBlockComment = false;

    while (getline(file, line)) {
        if (firstLine && line.size() >= 3 &&
            (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF) {
            line = line.substr(3);
        }
        firstLine = false;

        line = removeComments(line, inBlockComment);
        if (trim(line).empty()) {
            continue;
        }
        IncludeInfo include{};
        if (parseAllowedLine(line, include)) {
            allowed.push_back(include);
        } else {
            unrecognized.push_back(trim(line));
        }
    }

    return true;
}
