// benchmark.cpp - experiments for the empirical comparison.
#include "benchmark.h"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>

#include "allocation.h"
#include "core.h"
#include "dp.h"

City randomCity(int n, long long m, int hospitals, std::mt19937& rng) {
    City c;
    c.n = n;
    c.adj.assign(n, {});
    std::uniform_int_distribution<int> minutes(1, 30);
    auto addRoad = [&](int u, int v) {
        int w = minutes(rng);
        c.adj[u].push_back({v, w});
        c.adj[v].push_back({u, w});
    };
    // A random tree first, so every junction is reachable; then extra roads.
    for (int v = 1; v < n; v++) addRoad(std::uniform_int_distribution<int>(0, v - 1)(rng), v);
    std::uniform_int_distribution<int> node(0, n - 1);
    for (long long i = n - 1; i < m; i++) addRoad(node(rng), node(rng));

    std::uniform_int_distribution<int> beds(1, 3);
    for (int h = 0; h < hospitals; h++) c.hospitals.push_back({node(rng), beds(rng)});
    c.incident = 0;
    return c;
}

bool writeCityFile(const City& city, const std::string& path, std::string& error) {
    std::ofstream out(path);
    if (!out) {
        error = "cannot write file: " + path;
        return false;
    }
    // Every road (self-loops too) is stored twice in adj, so write it once:
    // only when u <= v, and for a self-loop only every other copy.
    long long m = 0;
    for (int u = 0; u < city.n; u++) m += city.adj[u].size();
    m /= 2;
    out << "# junctions roads\n" << city.n << " " << m << "\n# from to minutes\n";
    for (int u = 0; u < city.n; u++) {
        bool skipLoop = false;
        for (const Edge& e : city.adj[u]) {
            if (e.to < u) continue;
            if (e.to == u) {
                skipLoop = !skipLoop;
                if (!skipLoop) continue;
            }
            out << u << " " << e.to << " " << e.minutes << "\n";
        }
    }
    out << "# hospitals: count, then junction and free beds\n" << city.hospitals.size() << "\n";
    for (const Hospital& h : city.hospitals) out << h.node << " " << h.freeBeds << "\n";
    out << "# incident junction\n" << city.incident << "\n";
    return true;
}

namespace {

double msSince(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

// Runs one single-source algorithm `reps` times on the city; returns average ms.
double timeAlgo(const std::string& algo, const City& c, int reps, long long& ops, std::vector<long long>& dist) {
    std::vector<int> parent;
    std::vector<std::vector<long long>> d;
    std::vector<std::vector<int>> pred;
    g_opCount = 0;
    auto start = std::chrono::steady_clock::now();
    for (int r = 0; r < reps; r++) {
        if (algo == "array") dijkstraArray(c, 0, dist, parent);
        else if (algo == "heap") dijkstraHeap(c, 0, dist, parent);
        else if (algo == "bellman") bellmanFord(c, 0, dist, parent);
        else {
            floydWarshall(c, d, pred);
            dist = d[0];
        }
    }
    ops = g_opCount / reps;
    return msSince(start) / reps;
}

bool shortestPaths(const std::string& dir, bool quick) {
    std::ofstream csv(dir + "/shortest_paths.csv");
    if (!csv) return false;
    csv << "density,junctions,roads,algorithm,avg_ms,operations\n";
    std::cout << "\nExperiment 1: shortest-path algorithms (avg ms / operations)\n";
    std::printf("%-7s %6s %8s | %-9s %12s %14s\n", "density", "V", "E", "algorithm", "avg ms", "operations");

    struct Size { const char* density; int n; };
    std::vector<Size> sizes = quick ? std::vector<Size>{{"sparse", 250}, {"sparse", 500}, {"sparse", 1000}, {"dense", 250}, {"dense", 500}}
                                    : std::vector<Size>{{"sparse", 250}, {"sparse", 500}, {"sparse", 1000}, {"sparse", 2000}, {"sparse", 4000},
                                                        {"sparse", 8000}, {"sparse", 16000}, {"dense", 250}, {"dense", 500}, {"dense", 1000}, {"dense", 2000}};
    std::mt19937 rng(42);
    for (const Size& s : sizes) {
        bool dense = std::string(s.density) == "dense";
        long long m = dense ? (long long)s.n * (s.n - 1) / 8 : 4LL * s.n;
        City c = randomCity(s.n, m, 0, rng);
        std::vector<long long> reference;
        for (const char* algo : {"array", "heap", "bellman", "floyd"}) {
            std::string a = algo;
            if (a == "floyd" && s.n > 1000) continue;    // O(V^3): ~1e9 steps already at 1000
            if (a == "bellman" && s.n > 4000) continue;  // O(V*E) gets slow
            int reps = (a == "floyd" || a == "bellman") ? 1 : 3;
            long long ops;
            std::vector<long long> dist;
            double ms = timeAlgo(a, c, reps, ops, dist);
            if (reference.empty()) reference = dist;
            else if (dist != reference) std::cout << "WARNING: " << a << " disagrees with array on V=" << s.n << "\n";
            csv << s.density << "," << s.n << "," << m << "," << a << "," << ms << "," << ops << "\n";
            std::printf("%-7s %6d %8lld | %-9s %12.3f %14lld\n", s.density, s.n, m, algo, ms, ops);
        }
    }
    return true;
}

bool manyQueries(const std::string& dir, bool quick) {
    std::ofstream csv(dir + "/many_queries.csv");
    if (!csv) return false;
    int n = quick ? 300 : 500;
    std::mt19937 rng(7);
    City c = randomCity(n, 4LL * n, 0, rng);
    std::cout << "\nExperiment 2: Q dispatch queries on one city (V=" << n << ", E=" << 4 * n << ")\n";
    std::printf("%8s | %18s %22s\n", "queries", "Dijkstra each (ms)", "Floyd once + lookup (ms)");
    csv << "junctions,queries,dijkstra_heap_total_ms,floyd_total_ms\n";

    // Floyd-Warshall cost does not depend on Q: run it once.
    std::vector<std::vector<long long>> d;
    std::vector<std::vector<int>> pred;
    auto start = std::chrono::steady_clock::now();
    floydWarshall(c, d, pred);
    double floydMs = msSince(start);

    std::uniform_int_distribution<int> node(0, n - 1);
    for (int q : {1, 10, 100, 1000, 10000}) {
        if (quick && q > 1000) break;
        std::vector<long long> dist;
        std::vector<int> parent;
        long long checksum1 = 0, checksum2 = 0;
        auto s1 = std::chrono::steady_clock::now();
        std::mt19937 qrng(q);
        for (int i = 0; i < q; i++) {
            int a = node(qrng), b = node(qrng);
            dijkstraHeap(c, a, dist, parent);
            checksum1 += dist[b];
        }
        double dijkstraMs = msSince(s1);
        auto s2 = std::chrono::steady_clock::now();
        qrng.seed(q);
        for (int i = 0; i < q; i++) {
            int a = node(qrng), b = node(qrng);
            checksum2 += d[a][b];
        }
        double lookupMs = floydMs + msSince(s2);
        if (checksum1 != checksum2) std::cout << "WARNING: Floyd and Dijkstra disagree\n";
        csv << n << "," << q << "," << dijkstraMs << "," << lookupMs << "\n";
        std::printf("%8d | %18.2f %22.2f\n", q, dijkstraMs, lookupMs);
    }
    return true;
}

bool allocation(const std::string& dir, bool quick) {
    std::ofstream csv(dir + "/allocation.csv");
    if (!csv) return false;
    const int n = quick ? 500 : 2000, hospitals = 10, trials = quick ? 3 : 20;
    const long long limit = 25;
    std::cout << "\nExperiment 3: many patients, " << hospitals << " hospitals (1-3 beds), limit " << limit
              << " min, avg of " << trials << " cities\n";
    std::printf("%8s | %13s %15s | %13s %15s\n", "patients", "greedy served", "matching served", "greedy ms",
                "matching ms");
    csv << "patients,greedy_served,matching_served,greedy_total_eta,matching_total_eta,greedy_ms,matching_ms\n";

    for (int patients : {5, 10, 20, 30, 40}) {
        double gs = 0, ms = 0, ge = 0, me = 0, gt = 0, mt = 0;
        for (int t = 0; t < trials; t++) {
            std::mt19937 rng(1000 + t);
            City c = randomCity(n, 4LL * n, hospitals, rng);
            std::uniform_int_distribution<int> node(0, n - 1);
            std::vector<int> incidents;
            for (int i = 0; i < patients; i++) incidents.push_back(node(rng));
            auto eta = buildEtaTable(c, incidents);

            auto s1 = std::chrono::steady_clock::now();
            AllocationResult g = greedyAllocate(c, incidents, eta, limit);
            gt += msSince(s1);
            auto s2 = std::chrono::steady_clock::now();
            AllocationResult m = matchingAllocate(c, incidents, eta, limit);
            mt += msSince(s2);

            gs += g.served; ms += m.served; ge += g.totalEta; me += m.totalEta;
        }
        gs /= trials; ms /= trials; ge /= trials; me /= trials; gt /= trials; mt /= trials;
        csv << patients << "," << gs << "," << ms << "," << ge << "," << me << "," << gt << "," << mt << "\n";
        std::printf("%8d | %13.1f %15.1f | %13.4f %15.4f\n", patients, gs, ms, gt, mt);
    }
    return true;
}

// Worst case for Bellman-Ford: a single chain numbered so that each pass can
// only move one step further (0 - n-1 - n-2 - ... - 1). It needs all V-1 passes.
bool adversarial(const std::string& dir, bool quick) {
    std::ofstream csv(dir + "/adversarial.csv");
    if (!csv) return false;
    std::cout << "\nExperiment 4: adversarial chain city (worst case for Bellman-Ford)\n";
    std::printf("%6s | %-9s %12s %14s\n", "V", "algorithm", "avg ms", "operations");
    csv << "junctions,algorithm,avg_ms,operations\n";
    std::vector<int> sizes = quick ? std::vector<int>{250, 500, 1000} : std::vector<int>{500, 1000, 2000, 4000, 8000};
    for (int n : sizes) {
        City c;
        c.n = n;
        c.adj.assign(n, {});
        auto addRoad = [&](int u, int v) {
            c.adj[u].push_back({v, 1});
            c.adj[v].push_back({u, 1});
        };
        if (n > 1) addRoad(0, n - 1);
        for (int v = n - 1; v > 1; v--) addRoad(v, v - 1);
        for (const char* algo : {"array", "heap", "bellman"}) {
            long long ops;
            std::vector<long long> dist;
            double ms = timeAlgo(algo, c, 1, ops, dist);
            csv << n << "," << algo << "," << ms << "," << ops << "\n";
            std::printf("%6d | %-9s %12.3f %14lld\n", n, algo, ms, ops);
        }
    }
    return true;
}

}  // namespace

bool runAllExperiments(const std::string& dir, bool quick) {
    return shortestPaths(dir, quick) && manyQueries(dir, quick) && allocation(dir, quick) && adversarial(dir, quick);
}
