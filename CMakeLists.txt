cmake_minimum_required(VERSION 3.14)
project(IncludeChecker CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(include_lib
    src/allowed_list.cpp
    src/parser.cpp
    src/checker.cpp
)
target_include_directories(include_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(include_checker src/main.cpp)
target_link_libraries(include_checker PRIVATE include_lib)

include(FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest
    GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(tests
    tests/test_parser.cpp
    tests/test_allowed_list.cpp
    tests/test_checker.cpp
)
target_link_libraries(tests PRIVATE include_lib GTest::gtest_main)
add_test(NAME tests COMMAND tests)
