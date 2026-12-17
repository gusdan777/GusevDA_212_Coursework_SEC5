#include <gtest/gtest.h>

#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "checker.hpp"
#include "test_helpers.hpp"

using namespace std;
namespace fs = std::filesystem;

class CheckIncludesTest : public TempDirTest {
protected:
    ostringstream out;
    ostringstream err;

    int run() {
        return checkIncludes(dir.u8string(),
                             (dir / "allowed.txt").u8string(),
                             out, err);
    }
};

static bool contains(const string& text, const string& part) {
    return text.find(part) != string::npos;
}

class FindCppFilesTest : public TempDirTest {};

static bool containsFileName(const vector<string>& files, const string& name) {
    for (const string& f : files) {
        if (fs::path(f).filename().string() == name) {
            return true;
        }
    }
    return false;
}

TEST_F(FindCppFilesTest, FindsOnlyCppFiles) {
    writeFile(dir / "a.cpp", "");
    writeFile(dir / "b.h", "");
    writeFile(dir / "c.txt", "");

    vector<string> files = findCppFiles(dir.u8string());

    ASSERT_EQ(files.size(), 1u);
    EXPECT_TRUE(containsFileName(files, "a.cpp"));
}

TEST_F(FindCppFilesTest, SearchesInSubfolders) {
    writeFile(dir / "a.cpp", "");
    writeFile(dir / "sub" / "b.cpp", "");
    writeFile(dir / "sub" / "deep" / "c.cpp", "");

    vector<string> files = findCppFiles(dir.u8string());

    ASSERT_EQ(files.size(), 3u);
    EXPECT_TRUE(containsFileName(files, "a.cpp"));
    EXPECT_TRUE(containsFileName(files, "b.cpp"));
    EXPECT_TRUE(containsFileName(files, "c.cpp"));
}

TEST_F(FindCppFilesTest, UpperCaseExtension) {
    writeFile(dir / "a.CPP", "");

    vector<string> files = findCppFiles(dir.u8string());

    EXPECT_EQ(files.size(), 1u);
}

TEST_F(FindCppFilesTest, EmptyFolder) {
    EXPECT_TRUE(findCppFiles(dir.u8string()).empty());
}

TEST_F(FindCppFilesTest, FolderDoesNotExist) {
    EXPECT_THROW(findCppFiles((dir / "no_such_folder").u8string()), runtime_error);
}

TEST_F(FindCppFilesTest, PathIsFileNotFolder) {
    writeFile(dir / "a.cpp", "");

    EXPECT_THROW(findCppFiles((dir / "a.cpp").u8string()), runtime_error);
}

TEST_F(FindCppFilesTest, RussianFolderName) {
    fs::path ruDir = dir / fs::u8path(u8"папка");
    writeFile(ruDir / "a.cpp", "");

    vector<string> files = findCppFiles(dir.u8string());

    EXPECT_EQ(files.size(), 1u);
}

TEST_F(CheckIncludesTest, AllIncludesAllowed) {
    writeFile(dir / "allowed.txt", "<vector>\n\"my.h\"\n");
    writeFile(dir / "a.cpp", "#include <vector>\n#include \"my.h\"\n");

    EXPECT_EQ(run(), Success);
    EXPECT_TRUE(out.str().empty());
    EXPECT_TRUE(err.str().empty());
}

TEST_F(CheckIncludesTest, ForbiddenSystemInclude) {
    writeFile(dir / "allowed.txt", "<vector>\n");
    writeFile(dir / "a.cpp", "#include <vector>\n#include <map>\n");

    EXPECT_EQ(run(), ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "a.cpp"));
    EXPECT_TRUE(contains(out.str(), "2: <map>"));
    EXPECT_FALSE(contains(out.str(), "<vector>"));
}

TEST_F(CheckIncludesTest, ForbiddenUserInclude) {
    writeFile(dir / "allowed.txt", "<vector>\n");
    writeFile(dir / "a.cpp", "#include \"secret.h\"\n");

    EXPECT_EQ(run(), ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "1: \"secret.h\""));
}

TEST_F(CheckIncludesTest, ForbiddenIncludesInSeveralFiles) {
    writeFile(dir / "allowed.txt", "<vector>\n");
    writeFile(dir / "a.cpp", "#include <map>\n");
    writeFile(dir / "sub" / "b.cpp", "#include <set>\n");

    EXPECT_EQ(run(), ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "a.cpp"));
    EXPECT_TRUE(contains(out.str(), "b.cpp"));
    EXPECT_TRUE(contains(out.str(), "<map>"));
    EXPECT_TRUE(contains(out.str(), "<set>"));
}

TEST_F(CheckIncludesTest, CleanFileIsNotMentioned) {
    writeFile(dir / "allowed.txt", "<vector>\n");
    writeFile(dir / "good.cpp", "#include <vector>\n");
    writeFile(dir / "bad.cpp", "#include <map>\n");

    EXPECT_EQ(run(), ForbiddenIncludes);
    EXPECT_FALSE(contains(out.str(), "good.cpp"));
    EXPECT_TRUE(contains(out.str(), "bad.cpp"));
}

TEST_F(CheckIncludesTest, AllowedMacroInclude) {
    writeFile(dir / "allowed.txt", "#include CONFIG_HEADER\n");
    writeFile(dir / "a.cpp", "#include CONFIG_HEADER\n");

    EXPECT_EQ(run(), Success);
}

TEST_F(CheckIncludesTest, ForbiddenMacroIncludePrintedWithoutQuotes) {
    writeFile(dir / "allowed.txt", "<vector>\n");
    writeFile(dir / "a.cpp", "#include MY_HEADER\n");

    EXPECT_EQ(run(), ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "1: MY_HEADER"));
    EXPECT_FALSE(contains(out.str(), "\"MY_HEADER\""));
}

TEST_F(CheckIncludesTest, CommentedIncludeIsNotForbidden) {
    writeFile(dir / "allowed.txt", "<vector>\n");
    writeFile(dir / "a.cpp", "#include <vector>\n// #include <map>\n");

    EXPECT_EQ(run(), Success);
}

TEST_F(CheckIncludesTest, AllowedFileDoesNotExist) {
    writeFile(dir / "a.cpp", "#include <vector>\n");
    EXPECT_EQ(run(), AllowedFileError);
    EXPECT_TRUE(contains(err.str(), "не удалось открыть файл"));
    EXPECT_TRUE(out.str().empty());
}

TEST_F(CheckIncludesTest, UnrecognizedLinesGiveWarningOnly) {
    writeFile(dir / "allowed.txt", "<vector>\n#pragma once\n");
    writeFile(dir / "a.cpp", "#include <vector>\n");

    EXPECT_EQ(run(), Success);
    EXPECT_TRUE(contains(err.str(), "не распознаны записи"));
    EXPECT_TRUE(contains(err.str(), "#pragma once"));
}

TEST_F(CheckIncludesTest, NoCppFilesInFolder) {
    writeFile(dir / "allowed.txt", "<vector>\n");
    writeFile(dir / "a.h", "#include <map>\n");

    EXPECT_EQ(run(), EmptyFolder);
    EXPECT_TRUE(contains(err.str(), "не найдено .cpp файлов"));
}

TEST_F(CheckIncludesTest, FolderDoesNotExist) {
    writeFile(dir / "allowed.txt", "<vector>\n");

    int code = checkIncludes((dir / "no_such_folder").u8string(),
                             (dir / "allowed.txt").u8string(),
                             out, err);

    EXPECT_EQ(code, SourceFileError);
    EXPECT_TRUE(contains(err.str(), "Ошибка"));
}

TEST(FindForbiddenIncludes, OneForbidden) {
    vector<IncludeInfo> allowed = {
        {"vector", true, false, 0}
    };
    vector<IncludeInfo> includes = {
        {"vector", true, false, 1},
        {"map", true, false, 2}
    };

    vector<IncludeInfo> res = findForbiddenIncludes(includes, allowed);

    ASSERT_EQ(res.size(), 1u);
    EXPECT_EQ(res[0].name, "map");
    EXPECT_EQ(res[0].line, 2);
}

TEST(FindForbiddenIncludes, EmptyAllowedMeansAllForbidden) {
    vector<IncludeInfo> allowed;
    vector<IncludeInfo> includes = {
        {"vector", true, false, 1},
        {"my.h", false, false, 2}
    };

    EXPECT_EQ(findForbiddenIncludes(includes, allowed).size(), 2u);
}

TEST(FindForbiddenIncludes, SystemFlagMatters) {
    vector<IncludeInfo> allowed = {
        {"vector", true, false, 0}
    };
    vector<IncludeInfo> includes = {
        {"vector", false, false, 1}
    };

    EXPECT_EQ(findForbiddenIncludes(includes, allowed).size(), 1u);
}

TEST(FindForbiddenIncludes, MacroFlagMatters) {
    vector<IncludeInfo> allowed = {
        {"NAME", false, true, 0}
    };
    vector<IncludeInfo> includes = {
        {"NAME", false, false, 1}
    };

    EXPECT_EQ(findForbiddenIncludes(includes, allowed).size(), 1u);
}
