# Build:  make          -> ambulance, run_tests, bench
# Test:   make test
# Bench:  make bench-run  (writes results.csv)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra

COMMON = src/graph.cpp src/core.cpp src/dispatch.cpp
HEADERS = $(wildcard src/*.h)

all: ambulance run_tests bench

ambulance: src/main.cpp $(COMMON) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ src/main.cpp $(COMMON)

run_tests: tests/run_tests.cpp $(COMMON) $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ tests/run_tests.cpp $(COMMON)

bench: src/bench.cpp src/core.cpp src/graph.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ src/bench.cpp src/core.cpp src/graph.cpp

test: run_tests
	./run_tests tests/cases

bench-run: bench
	./bench > results.csv
	cat results.csv

clean:
	rm -f ambulance run_tests bench results.csv ambulance.exe run_tests.exe bench.exe

.PHONY: all test bench-run clean
