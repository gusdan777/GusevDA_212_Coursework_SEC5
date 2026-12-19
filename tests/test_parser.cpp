#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "parser.hpp"
#include "test_helpers.hpp"

using namespace std;

TEST(IsMacroName, CorrectNames) {
    EXPECT_TRUE(isMacroName("NAME"));
    EXPECT_TRUE(isMacroName("_name1"));
    EXPECT_TRUE(isMacroName("a"));
}

TEST(IsMacroName, IncorrectNames) {
    EXPECT_FALSE(isMacroName(""));
    EXPECT_FALSE(isMacroName("1abc"));
    EXPECT_FALSE(isMacroName("a-b"));
    EXPECT_FALSE(isMacroName("a b"));
    EXPECT_FALSE(isMacroName("my.h"));
}

TEST(RemoveComments, LineComment) {
    bool inBlock = false;
    EXPECT_EQ(removeComments("int a; // text", inBlock), "int a; ");
    EXPECT_FALSE(inBlock);
}

TEST(RemoveComments, BlockCommentInOneLine) {
    bool inBlock = false;
    EXPECT_EQ(removeComments("a/* x */b", inBlock), "a  b");
    EXPECT_FALSE(inBlock);
}

TEST(RemoveComments, BlockCommentOverSeveralLines) {
    bool inBlock = false;

    EXPECT_EQ(removeComments("a /* start", inBlock), "a  ");
    EXPECT_TRUE(inBlock);

    EXPECT_EQ(removeComments("still comment", inBlock), "");
    EXPECT_TRUE(inBlock);

    EXPECT_EQ(removeComments("end */ b", inBlock), "  b");
    EXPECT_FALSE(inBlock);
}

TEST(RemoveComments, CommentSymbolsInsideString) {
    bool inBlock = false;
    string line = "const char* s = \"http://site\";";
    EXPECT_EQ(removeComments(line, inBlock), line);
}

TEST(ParseIncludeLine, SystemInclude) {
    IncludeInfo info{};
    ASSERT_TRUE(parseIncludeLine("#include <vector>", info));
    EXPECT_EQ(info.name, "vector");
    EXPECT_TRUE(info.isSystem);
    EXPECT_FALSE(info.isMacro);
}

TEST(ParseIncludeLine, UserHeader) {
    IncludeInfo info{};
    ASSERT_TRUE(parseIncludeLine("#include \"my.h\"", info));
    EXPECT_EQ(info.name, "my.h");
    EXPECT_FALSE(info.isSystem);
}

TEST(ParseIncludeLine, SpacesAroundHash) {
    IncludeInfo info{};
    ASSERT_TRUE(parseIncludeLine("   #   include <map>", info));
    EXPECT_EQ(info.name, "map");
}

TEST(ParseIncludeLine, NoSpaceBeforeBracket) {
    IncludeInfo info{};
    ASSERT_TRUE(parseIncludeLine("#include<set>", info));
    EXPECT_EQ(info.name, "set");
    ASSERT_TRUE(parseIncludeLine("#include\"a.h\"", info));
    EXPECT_EQ(info.name, "a.h");
}

TEST(ParseIncludeLine, MacroInclude) {
    IncludeInfo info{};
    ASSERT_TRUE(parseIncludeLine("#include MY_HEADER", info));
    EXPECT_EQ(info.name, "MY_HEADER");
    EXPECT_FALSE(info.isSystem);
    EXPECT_TRUE(info.isMacro);
}

TEST(ParseIncludeLine, NotInclude) {
    IncludeInfo info{};
    EXPECT_FALSE(parseIncludeLine("", info));
    EXPECT_FALSE(parseIncludeLine("int x = 5;", info));
    EXPECT_FALSE(parseIncludeLine("#define X 5", info));
    EXPECT_FALSE(parseIncludeLine("include <vector>", info));
    EXPECT_FALSE(parseIncludeLine("#includes <vector>", info));
}

TEST(ParseIncludeLine, BrokenInclude) {
    IncludeInfo info{};
    EXPECT_FALSE(parseIncludeLine("#include", info));
    EXPECT_FALSE(parseIncludeLine("#include <vector", info));
    EXPECT_FALSE(parseIncludeLine("#include \"a.h", info));
    EXPECT_FALSE(parseIncludeLine("#include 123abc", info));
}

TEST(ParseIncludeLine, EmptyName) {
    IncludeInfo info{};
    EXPECT_FALSE(parseIncludeLine("#include <>", info));
    EXPECT_FALSE(parseIncludeLine("#include \"\"", info));
}

TEST(ParseIncludeLine, SpaceInsideName) {
    IncludeInfo info{};
    EXPECT_FALSE(parseIncludeLine("#include <foo bar>", info));
}

TEST(ParseIncludeLine, SpacesInsideBracketsAreTrimmed) {
    IncludeInfo info{};
    ASSERT_TRUE(parseIncludeLine("#include < vector >", info));
    EXPECT_EQ(info.name, "vector");
}

TEST(FindIncludesInFile, FindsAllIncludesWithLineNumbers) {
    prepareDir();
    writeFile(testPath("a.cpp"),
        "#include <vector>\n"
        "#include \"my.h\"\n"
        "int main() {}\n"
        "#include <map>\n");

    vector<IncludeInfo> res = findIncludesInFile(testPath("a.cpp"));

    ASSERT_EQ(res.size(), 3u);
    EXPECT_EQ(res[0].name, "vector");
    EXPECT_EQ(res[0].line, 1);
    EXPECT_EQ(res[1].name, "my.h");
    EXPECT_EQ(res[1].line, 2);
    EXPECT_EQ(res[2].name, "map");
    EXPECT_EQ(res[2].line, 4);
}

TEST(FindIncludesInFile, FileWithoutIncludes) {
    prepareDir();
    writeFile(testPath("a.cpp"), "int main() { return 0; }\n");

    EXPECT_TRUE(findIncludesInFile(testPath("a.cpp")).empty());
}

TEST(FindIncludesInFile, IgnoresCommentedIncludes) {
    prepareDir();
    writeFile(testPath("a.cpp"),
        "// #include <a>\n"
        "/* #include <b>\n"
        "#include <c> */\n"
        "#include <d>\n");

    vector<IncludeInfo> res = findIncludesInFile(testPath("a.cpp"));

    ASSERT_EQ(res.size(), 1u);
    EXPECT_EQ(res[0].name, "d");
    EXPECT_EQ(res[0].line, 4);
}

TEST(FindIncludesInFile, LineContinuation) {
    prepareDir();
    writeFile(testPath("a.cpp"),
        "#include \\\n"
        "<vector>\n"
        "#include <map>\n");

    vector<IncludeInfo> res = findIncludesInFile(testPath("a.cpp"));

    ASSERT_EQ(res.size(), 2u);
    EXPECT_EQ(res[0].name, "vector");
    EXPECT_EQ(res[0].line, 1);
    EXPECT_EQ(res[1].name, "map");
    EXPECT_EQ(res[1].line, 3);
}

TEST(FindIncludesInFile, NonexistentFileThrows) {
    prepareDir();

    EXPECT_THROW(findIncludesInFile(testPath("no_such_file.cpp")), runtime_error);
}
