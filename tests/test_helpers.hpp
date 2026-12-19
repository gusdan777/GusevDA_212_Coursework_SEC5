#pragma once

#include <filesystem>
#include <fstream>
#include <string>

const std::string TEST_DIR = "test_tmp";

inline void prepareDir() {
    std::filesystem::remove_all(TEST_DIR);
    std::filesystem::create_directories(TEST_DIR);
}

inline std::string testPath(const std::string& name) {
    return TEST_DIR + "/" + name;
}

inline void writeFile(const std::string& path, const std::string& text) {
    std::filesystem::path p = std::filesystem::u8path(path);
    std::filesystem::create_directories(p.parent_path());
    std::ofstream out(p);
    out << text;
}
