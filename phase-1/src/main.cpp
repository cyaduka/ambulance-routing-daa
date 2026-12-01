// main.cpp - command-line dispatcher.
// Usage: ambulance <city-file> [array|heap]
#include <iostream>
#include <string>

#include "dispatch.h"
#include "graph.h"

int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) {
        std::cout << "Usage: ambulance <city-file> [array|heap]\n";
        return 1;
    }
    std::string algo = argc == 3 ? argv[2] : "array";
    if (algo != "array" && algo != "heap") {
        std::cout << "ERROR: algorithm must be 'array' or 'heap'\n";
        return 1;
    }

    City city;
    std::string error;
    if (!loadCity(argv[1], city, error)) {
        std::cout << "ERROR: " << error << "\n";
        return 1;
    }
    std::cout << runDispatch(city, algo);
    return 0;
}
