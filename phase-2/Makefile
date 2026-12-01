# Build:  make            -> ambulance, run_tests, bench
# Run:    ./ambulance     (menu)   or   ./ambulance <city-file> [array|heap|bellman|floyd]
# Test:   make test
# Bench:  make bench-run  (writes CSV files into results/)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

ALGO    = src/graph.cpp src/core.cpp src/dp.cpp src/dispatch.cpp src/allocation.cpp src/benchmark.cpp
HEADERS = $(wildcard src/*.h)

all: ambulance run_tests bench

ambulance: src/main.cpp $(ALGO) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ src/main.cpp $(ALGO)

run_tests: tests/run_tests.cpp $(ALGO) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ tests/run_tests.cpp $(ALGO)

bench: src/bench.cpp $(ALGO) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ src/bench.cpp $(ALGO)

test: run_tests
	./run_tests tests/cases

bench-run: bench
	mkdir -p results
	./bench results

clean:
	rm -f ambulance run_tests bench ambulance.exe run_tests.exe bench.exe

.PHONY: all test bench-run clean
