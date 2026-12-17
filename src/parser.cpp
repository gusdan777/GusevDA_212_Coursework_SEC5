#include "parser.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <cctype>

using namespace std;
namespace fs = std::filesystem;

string removeComments(const string& line, bool& inBlockComment) {
    string result;
    size_t i = 0;
    bool inString = false;

    while (i < line.size()) {
        if (inBlockComment) {
            if (line[i] == '*' && i + 1 < line.size() && line[i + 1] == '/') {
                inBlockComment = false;
                result += ' ';
                i += 2;
            } else {
                i++;
            }
        } else if (inString) {
            result += line[i];
            if (line[i] == '\\' && i + 1 < line.size()) {
                result += line[i + 1];
                i += 2;
            } else {
                if (line[i] == '"') inString = false;
                i++;
            }
        } else {
            if (line[i] == '"') {
                inString = true;
                result += line[i];
                i++;
            } else if (line[i] == '/' && i + 1 < line.size() && line[i + 1] == '/') {
                break;
            } else if (line[i] == '/' && i + 1 < line.size() && line[i + 1] == '*') {
                inBlockComment = true;
                result += ' ';
                i += 2;
            } else {
                result += line[i];
                i++;
            }
        }
    }

    return result;
}

static void skipSpaces(const string& s, size_t& pos) {
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t')) {
        pos++;
    }
}

bool isMacroName(const string& name) {
    if (name.empty() ||
        !(isalpha((unsigned char)name[0]) || name[0] == '_')) {
        return false;
    }
    for (size_t i = 1; i < name.size(); ++i) {
        if (!(isalnum((unsigned char)name[i]) || name[i] == '_')) {
            return false;
        }
    }
    return true;
}

string trim(const string& s) {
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

bool isGoodName(const string& s) {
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

bool parseIncludeLine(const string& line, IncludeInfo& result) {
    size_t pos = 0;
    skipSpaces(line, pos);

    if (pos >= line.size() || line[pos] != '#') {
        return false;
    }
    pos++;

    skipSpaces(line, pos);

    const string word = "include";
    if (line.compare(pos, word.size(), word) != 0) {
        return false;
    }
    pos += word.size();

    if (pos >= line.size()) {
        return false;
    }
    if (line[pos] != ' ' && line[pos] != '\t' &&
        line[pos] != '<' && line[pos] != '"') {
        return false;
    }
    skipSpaces(line, pos);
    if (pos >= line.size()) {
        return false;
    }

    result.isMacro = false;

    char closing;
    if (line[pos] == '<') {
        result.isSystem = true;
        closing = '>';
    } else if (line[pos] == '"') {
        result.isSystem = false;
        closing = '"';
    } else {
        string macro = line.substr(pos);
        size_t end = macro.find_first_of(" \t\r");
        if (end != string::npos) {
            macro.resize(end);
        }
        if (!isMacroName(macro)) {
            return false;
        }
        result.name = macro;
        result.isSystem = false;
        result.isMacro = true;
        return true;
    }
    pos++;

    size_t end = line.find(closing, pos);
    if (end == string::npos) {
        return false;
    }

    string name = trim(line.substr(pos, end - pos));
    if (!isGoodName(name)) {
        return false;
    }

    result.name = name;
    return true;
}

vector<IncludeInfo> findIncludesInFile(const string& filePath) {
    vector<IncludeInfo> includes;

    ifstream file(fs::u8path(filePath));
    if (!file.is_open()) {
        throw runtime_error("Не удалось открыть файл исходного кода: " + filePath);
    }

    string line;
    int lineNumber = 0;
    bool inBlockComment = false;

    while (getline(file, line)) {
        lineNumber++;
        int startLine = lineNumber;

        if (lineNumber == 1 && line.size() >= 3 &&
            (unsigned char)line[0] == 0xEF &&
            (unsigned char)line[1] == 0xBB &&
            (unsigned char)line[2] == 0xBF) {
            line = line.substr(3);
        }

        while (true) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty() || line.back() != '\\') {
                break;
            }
            line.pop_back();
            string next;
            if (!getline(file, next)) {
                break;
            }
            lineNumber++;
            line += next;
        }

        string clean = removeComments(line, inBlockComment);
        IncludeInfo info{};
        if (parseIncludeLine(clean, info)) {
            info.line = startLine;
            includes.push_back(info);
        }
    }

    if (file.bad()) {
        throw runtime_error("Ошибка чтения файла исходного кода: " + filePath);
    }

    return includes;
}
