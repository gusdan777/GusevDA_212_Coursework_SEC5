#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "checker.hpp"
#include "test_helpers.hpp"

using namespace std;

static bool contains(const string& text, const string& part) {
    return text.find(part) != string::npos;
}

TEST(FindCppFiles, FindsOnlyCppFiles) {
    prepareDir();
    writeFile(testPath("a.cpp"), "");
    writeFile(testPath("b.h"), "");
    writeFile(testPath("c.txt"), "");

    vector<string> files = findCppFiles(TEST_DIR);

    ASSERT_EQ(files.size(), 1u);
    EXPECT_TRUE(contains(files[0], "a.cpp"));
}

TEST(FindCppFiles, SearchesInSubfolders) {
    prepareDir();
    writeFile(testPath("a.cpp"), "");
    writeFile(testPath("sub/b.cpp"), "");
    writeFile(testPath("sub/deep/c.cpp"), "");

    EXPECT_EQ(findCppFiles(TEST_DIR).size(), 3u);
}

TEST(FindCppFiles, UpperCaseExtension) {
    prepareDir();
    writeFile(testPath("a.CPP"), "");

    EXPECT_EQ(findCppFiles(TEST_DIR).size(), 1u);
}

TEST(FindCppFiles, EmptyFolder) {
    prepareDir();

    EXPECT_TRUE(findCppFiles(TEST_DIR).empty());
}

TEST(FindCppFiles, FolderDoesNotExist) {
    prepareDir();

    EXPECT_THROW(findCppFiles(testPath("no_such_folder")), runtime_error);
}

TEST(FindCppFiles, PathIsFileNotFolder) {
    prepareDir();
    writeFile(testPath("a.cpp"), "");

    EXPECT_THROW(findCppFiles(testPath("a.cpp")), runtime_error);
}

TEST(FindCppFiles, RussianFolderName) {
    prepareDir();
    writeFile(testPath("папка/a.cpp"), "");

    EXPECT_EQ(findCppFiles(TEST_DIR).size(), 1u);
}

TEST(CheckIncludes, AllIncludesAllowed) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n\"my.h\"\n");
    writeFile(testPath("a.cpp"), "#include <vector>\n#include \"my.h\"\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, Success);
    EXPECT_TRUE(out.str().empty());
    EXPECT_TRUE(err.str().empty());
}

TEST(CheckIncludes, ForbiddenSystemInclude) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n");
    writeFile(testPath("a.cpp"), "#include <vector>\n#include <map>\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "a.cpp"));
    EXPECT_TRUE(contains(out.str(), "2: <map>"));
    EXPECT_FALSE(contains(out.str(), "<vector>"));
}

TEST(CheckIncludes, ForbiddenUserInclude) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n");
    writeFile(testPath("a.cpp"), "#include \"secret.h\"\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "1: \"secret.h\""));
}

TEST(CheckIncludes, ForbiddenIncludesInSeveralFiles) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n");
    writeFile(testPath("a.cpp"), "#include <map>\n");
    writeFile(testPath("sub/b.cpp"), "#include <set>\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "a.cpp"));
    EXPECT_TRUE(contains(out.str(), "b.cpp"));
    EXPECT_TRUE(contains(out.str(), "<map>"));
    EXPECT_TRUE(contains(out.str(), "<set>"));
}

TEST(CheckIncludes, CleanFileIsNotMentioned) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n");
    writeFile(testPath("good.cpp"), "#include <vector>\n");
    writeFile(testPath("bad.cpp"), "#include <map>\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, ForbiddenIncludes);
    EXPECT_FALSE(contains(out.str(), "good.cpp"));
    EXPECT_TRUE(contains(out.str(), "bad.cpp"));
}

TEST(CheckIncludes, AllowedMacroInclude) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "#include CONFIG_HEADER\n");
    writeFile(testPath("a.cpp"), "#include CONFIG_HEADER\n");
    ostringstream out, err;

    EXPECT_EQ(checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err), Success);
}

TEST(CheckIncludes, ForbiddenMacroIncludePrintedWithoutQuotes) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n");
    writeFile(testPath("a.cpp"), "#include MY_HEADER\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, ForbiddenIncludes);
    EXPECT_TRUE(contains(out.str(), "1: MY_HEADER"));
    EXPECT_FALSE(contains(out.str(), "\"MY_HEADER\""));
}

TEST(CheckIncludes, AllowedFileDoesNotExist) {
    prepareDir();
    writeFile(testPath("a.cpp"), "#include <vector>\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, AllowedFileError);
    EXPECT_TRUE(contains(err.str(), "не удалось открыть файл"));
    EXPECT_TRUE(out.str().empty());
}

TEST(CheckIncludes, UnrecognizedLinesGiveWarningOnly) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n#pragma once\n");
    writeFile(testPath("a.cpp"), "#include <vector>\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, Success);
    EXPECT_TRUE(contains(err.str(), "не распознаны записи"));
    EXPECT_TRUE(contains(err.str(), "#pragma once"));
}

TEST(CheckIncludes, NoCppFilesInFolder) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n");
    writeFile(testPath("a.h"), "#include <map>\n");
    ostringstream out, err;

    int code = checkIncludes(TEST_DIR, testPath("allowed.txt"), out, err);

    EXPECT_EQ(code, EmptyFolder);
    EXPECT_TRUE(contains(err.str(), "не найдено .cpp файлов"));
}

TEST(CheckIncludes, FolderDoesNotExist) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "<vector>\n");
    ostringstream out, err;

    int code = checkIncludes(testPath("no_such_folder"), testPath("allowed.txt"), out, err);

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
