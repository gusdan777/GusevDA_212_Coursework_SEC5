#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "allowed_list.hpp"
#include "test_helpers.hpp"

using namespace std;

class ReadAllowedListTest : public TempDirTest {};

TEST_F(ReadAllowedListTest, NonexistentFileReturnsFalse) {
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    EXPECT_FALSE(readAllowedList((dir / "no_such.txt").u8string(), allowed, unrecognized));
}

TEST_F(ReadAllowedListTest, AllKindsOfEntries) {
    writeFile(dir / "allowed.txt",
        "<vector>\n"
        "\"my.h\"\n"
        "\"mylib\"\n"
        "#include MY_HEADER\n"
        "#include <map>\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList((dir / "allowed.txt").u8string(), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 5u);
    EXPECT_TRUE(unrecognized.empty());

    EXPECT_EQ(allowed[0].name, "vector");
    EXPECT_TRUE(allowed[0].isSystem);
    EXPECT_FALSE(allowed[0].isMacro);

    EXPECT_EQ(allowed[1].name, "my.h");
    EXPECT_FALSE(allowed[1].isSystem);
    EXPECT_FALSE(allowed[1].isMacro);

    EXPECT_EQ(allowed[2].name, "mylib");
    EXPECT_FALSE(allowed[2].isSystem);
    EXPECT_FALSE(allowed[2].isMacro);

    EXPECT_EQ(allowed[3].name, "MY_HEADER");
    EXPECT_FALSE(allowed[3].isSystem);
    EXPECT_TRUE(allowed[3].isMacro);

    EXPECT_EQ(allowed[4].name, "map");
    EXPECT_TRUE(allowed[4].isSystem);
    EXPECT_FALSE(allowed[4].isMacro);
}

TEST_F(ReadAllowedListTest, SkipsCommentsAndEmptyLines) {
    writeFile(dir / "allowed.txt",
        "// comment\n"
        "\n"
        "   \n"
        "<vector> // trailing comment\n"
        "/* block\n"
        "comment */\n"
        "<map>\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList((dir / "allowed.txt").u8string(), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 2u);
    EXPECT_EQ(allowed[0].name, "vector");
    EXPECT_EQ(allowed[1].name, "map");
    EXPECT_TRUE(unrecognized.empty());
}

TEST_F(ReadAllowedListTest, UnrecognizedLines) {
    writeFile(dir / "allowed.txt",
        "<vector>\n"
        "#pragma once\n"
        "a b c\n"
        "#define MAX 5\n"
        "<>\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList((dir / "allowed.txt").u8string(), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 1u);
    ASSERT_EQ(unrecognized.size(), 4u);
    EXPECT_EQ(unrecognized[0], "#pragma once");
    EXPECT_EQ(unrecognized[1], "a b c");
    EXPECT_EQ(unrecognized[2], "#define MAX 5");
    EXPECT_EQ(unrecognized[3], "<>");
}

TEST_F(ReadAllowedListTest, WindowsLineEndingsAndSpaces) {
    writeFile(dir / "allowed.txt", "  <vector>  \r\n\t\"my.h\"\r\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList((dir / "allowed.txt").u8string(), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 2u);
    EXPECT_EQ(allowed[0].name, "vector");
    EXPECT_EQ(allowed[1].name, "my.h");
}

TEST_F(ReadAllowedListTest, SkipsBom) {
    writeFile(dir / "allowed.txt", string("\xEF\xBB\xBF") + "<vector>\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList((dir / "allowed.txt").u8string(), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 1u);
    EXPECT_EQ(allowed[0].name, "vector");
    EXPECT_TRUE(unrecognized.empty());
}

