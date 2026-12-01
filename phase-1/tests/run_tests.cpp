// run_tests.cpp - runs every case in tests/cases with both algorithms and
// compares the output against the matching .expected file.
// Usage: run_tests [cases-folder]
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/dispatch.h"
#include "../src/graph.h"

namespace fs = std::filesystem;

static std::string readFile(const std::string& path) {
    std::ifstream in(path);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// Produces exactly what the ambulance program would print for this file.
static std::string runCase(const std::string& path, const std::string& algo) {
    City city;
    std::string error;
    if (!loadCity(path, city, error)) return "ERROR: " + error + "\n";
    return runDispatch(city, algo);
}

static std::string oneLine(std::string s) {
    std::replace(s.begin(), s.end(), '\n', '|');
    return s;
}

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "tests/cases";
    std::vector<std::string> cases;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.path().extension() == ".txt") cases.push_back(e.path().string());
    std::sort(cases.begin(), cases.end());

    int pass = 0, total = 0;
    auto check = [&](const std::string& name, const std::string& algo, const std::string& expected,
                     const std::string& actual) {
        total++;
        bool ok = expected == actual;
        if (ok) pass++;
        std::cout << (ok ? "PASS " : "FAIL ") << algo << "  " << name << "\n";
        if (!ok) {
            std::cout << "     expected: " << oneLine(expected) << "\n";
            std::cout << "     actual:   " << oneLine(actual) << "\n";
        }
    };

    for (const auto& c : cases) {
        std::string expected = readFile(c.substr(0, c.size() - 4) + ".expected");
        std::string name = fs::path(c).stem().string();
        for (const char* algo : {"array", "heap"}) check(name, algo, expected, runCase(c, algo));
    }
    // A file that does not exist at all.
    std::string missing = dir + "/does_not_exist.txt";
    check("19_invalid_missing_file", "array", "ERROR: cannot open file: " + missing + "\n",
          runCase(missing, "array"));

    std::cout << "\n" << pass << " / " << total << " passed\n";
    return pass == total ? 0 : 1;
}
