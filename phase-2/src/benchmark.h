// benchmark.h - random city generator and the experiments behind the
// complexity comparison. Used by both the `bench` program and the menu app.
#ifndef BENCHMARK_H
#define BENCHMARK_H

#include <random>
#include <string>

#include "graph.h"

// Random connected city with n junctions and m roads (m >= n - 1), road times
// 1..30 minutes, `hospitals` hospitals with 1..3 free beds each, incident at 0.
City randomCity(int n, long long m, int hospitals, std::mt19937& rng);

// Writes a city in the same text format loadCity reads.
bool writeCityFile(const City& city, const std::string& path, std::string& error);

// Experiment 1: time and operation count of all four shortest-path algorithms
// on sparse and dense cities of growing size. Writes <dir>/shortest_paths.csv.
// Experiment 2: answering Q dispatch queries with Dijkstra each time vs one
// Floyd-Warshall run. Writes <dir>/many_queries.csv.
// Experiment 3: greedy vs matching allocation as the number of patients grows.
// Writes <dir>/allocation.csv.
// Experiment 4: a chain-shaped city that forces Bellman-Ford into its worst
// case. Writes <dir>/adversarial.csv.
// `quick` uses smaller sizes so it finishes in a few seconds.
// Progress and tables are printed to stdout. Returns false if a file can't be written.
bool runAllExperiments(const std::string& dir, bool quick);

#endif
