// bench.cpp - runs every experiment and writes CSV files.
// Usage: bench [output-folder] [--quick]
#include <iostream>
#include <string>

#include "benchmark.h"

int main(int argc, char** argv) {
    std::string dir = "results";
    bool quick = false;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        if (a == "--quick") quick = true;
        else dir = a;
    }
    if (!runAllExperiments(dir, quick)) {
        std::cout << "ERROR: cannot write CSV files into folder '" << dir << "' (does it exist?)\n";
        return 1;
    }
    std::cout << "\nCSV files written to " << dir << "/\n";
    return 0;
}
