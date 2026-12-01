// bench.cpp - empirical comparison of dijkstraArray vs dijkstraHeap.
// Builds random connected cities (fixed seed, so results are reproducible),
// times both algorithms and counts operations. Prints CSV to stdout.
// Usage: bench > results.csv
#include <chrono>
#include <iostream>
#include <random>
#include <string>

#include "core.h"

// Random connected city: first a random tree (guarantees connectivity),
// then extra random roads until there are m roads in total.
static City randomCity(int n, long long m, std::mt19937& rng) {
    City c;
    c.n = n;
    c.adj.assign(n, {});
    std::uniform_int_distribution<int> minutes(1, 30);
    auto addRoad = [&](int u, int v) {
        int w = minutes(rng);
        c.adj[u].push_back({v, w});
        c.adj[v].push_back({u, w});
    };
    for (int v = 1; v < n; v++) addRoad(std::uniform_int_distribution<int>(0, v - 1)(rng), v);
    std::uniform_int_distribution<int> node(0, n - 1);
    for (long long i = n - 1; i < m; i++) addRoad(node(rng), node(rng));
    c.incident = 0;
    return c;
}

// Runs one algorithm `reps` times; returns average milliseconds and sets ops.
template <typename F>
static double timeIt(F algo, const City& c, int reps, long long& ops, std::vector<long long>& dist) {
    std::vector<int> parent;
    g_opCount = 0;
    auto start = std::chrono::steady_clock::now();
    for (int r = 0; r < reps; r++) algo(c, c.incident, dist, parent);
    auto end = std::chrono::steady_clock::now();
    ops = g_opCount / reps;
    return std::chrono::duration<double, std::milli>(end - start).count() / reps;
}

int main() {
    std::mt19937 rng(42);
    const int reps = 3;
    std::cout << "density,junctions,roads,algorithm,avg_ms,operations\n";

    struct Run { const char* density; int n; };
    const Run runs[] = {{"sparse", 500},  {"sparse", 1000}, {"sparse", 2000}, {"sparse", 4000},
                        {"sparse", 8000}, {"sparse", 16000}, {"dense", 250},  {"dense", 500},
                        {"dense", 1000},  {"dense", 2000}};

    for (const Run& r : runs) {
        // sparse: about 4 roads per junction; dense: about a quarter of all possible roads.
        long long m = std::string(r.density) == "sparse" ? 4LL * r.n : (long long)r.n * (r.n - 1) / 8;
        City c = randomCity(r.n, m, rng);

        std::vector<long long> d1, d2;
        long long ops1, ops2;
        double t1 = timeIt(dijkstraArray, c, reps, ops1, d1);
        double t2 = timeIt(dijkstraHeap, c, reps, ops2, d2);
        if (d1 != d2) std::cerr << "WARNING: array and heap disagree on n=" << r.n << "\n";

        std::cout << r.density << "," << r.n << "," << m << ",array," << t1 << "," << ops1 << "\n";
        std::cout << r.density << "," << r.n << "," << m << ",heap," << t2 << "," << ops2 << "\n";
    }
    return 0;
}
