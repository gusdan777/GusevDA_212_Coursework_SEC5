#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "allowed_list.hpp"
#include "test_helpers.hpp"

using namespace std;

TEST(ReadAllowedList, NonexistentFileReturnsFalse) {
    prepareDir();
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    EXPECT_FALSE(readAllowedList(testPath("no_such.txt"), allowed, unrecognized));
}

TEST(ReadAllowedList, AllKindsOfEntries) {
    prepareDir();
    writeFile(testPath("allowed.txt"),
        "<vector>\n"
        "\"my.h\"\n"
        "#include MY_HEADER\n"
        "#include <map>\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList(testPath("allowed.txt"), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 4u);
    EXPECT_TRUE(unrecognized.empty());

    EXPECT_EQ(allowed[0].name, "vector");
    EXPECT_TRUE(allowed[0].isSystem);
    EXPECT_FALSE(allowed[0].isMacro);

    EXPECT_EQ(allowed[1].name, "my.h");
    EXPECT_FALSE(allowed[1].isSystem);
    EXPECT_FALSE(allowed[1].isMacro);

    EXPECT_EQ(allowed[2].name, "MY_HEADER");
    EXPECT_FALSE(allowed[2].isSystem);
    EXPECT_TRUE(allowed[2].isMacro);

    EXPECT_EQ(allowed[3].name, "map");
    EXPECT_TRUE(allowed[3].isSystem);
    EXPECT_FALSE(allowed[3].isMacro);
}

TEST(ReadAllowedList, SkipsCommentsAndEmptyLines) {
    prepareDir();
    writeFile(testPath("allowed.txt"),
        "// comment\n"
        "\n"
        "   \n"
        "<vector> // trailing comment\n"
        "/* block\n"
        "comment */\n"
        "<map>\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList(testPath("allowed.txt"), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 2u);
    EXPECT_EQ(allowed[0].name, "vector");
    EXPECT_EQ(allowed[1].name, "map");
    EXPECT_TRUE(unrecognized.empty());
}

TEST(ReadAllowedList, UnrecognizedLines) {
    prepareDir();
    writeFile(testPath("allowed.txt"),
        "<vector>\n"
        "#pragma once\n"
        "a b c\n"
        "#define MAX 5\n"
        "<>\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList(testPath("allowed.txt"), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 1u);
    ASSERT_EQ(unrecognized.size(), 4u);
    EXPECT_EQ(unrecognized[0], "#pragma once");
    EXPECT_EQ(unrecognized[1], "a b c");
    EXPECT_EQ(unrecognized[2], "#define MAX 5");
    EXPECT_EQ(unrecognized[3], "<>");
}

TEST(ReadAllowedList, SpacesAroundEntries) {
    prepareDir();
    writeFile(testPath("allowed.txt"), "  <vector>  \n\t\"my.h\"\n");
    vector<IncludeInfo> allowed;
    vector<string> unrecognized;

    ASSERT_TRUE(readAllowedList(testPath("allowed.txt"), allowed, unrecognized));
    ASSERT_EQ(allowed.size(), 2u);
    EXPECT_EQ(allowed[0].name, "vector");
    EXPECT_EQ(allowed[1].name, "my.h");
}
