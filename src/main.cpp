#include <iostream>
#include <string>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
#endif

#include "checker.hpp"

using namespace std;

int main() {
    #if defined(_WIN32) || defined(_WIN64)
        SetConsoleCP(CP_UTF8);
        SetConsoleOutputCP(CP_UTF8);
    #endif

    string path, filename;

    cout << "Введите путь: ";
    getline(cin, path);

    cout << "Введите путь к файлу со списком разрешённых includes: ";
    getline(cin, filename);

    return checkIncludes(path, filename, cout, cerr);
}
