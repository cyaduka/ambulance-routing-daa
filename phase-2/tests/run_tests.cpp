// run_tests.cpp - the full automated test suite.
//   Part A: every case file in tests/cases, run with all four algorithms
//   Part B: incident-list files in tests/incident_cases
//   Part C: hand-made allocation cases (greedy vs matching)
//   Part D: random cities, all four algorithms must agree and routes must be valid
//   Part E: random small allocations checked against a brute-force oracle
//   Part F: stress test on a 100,000-junction city
// Usage: run_tests [cases-folder]
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "../src/allocation.h"
#include "../src/benchmark.h"
#include "../src/core.h"
#include "../src/dispatch.h"
#include "../src/dp.h"
#include "../src/graph.h"

namespace fs = std::filesystem;

static int g_pass = 0, g_total = 0;

static void check(bool ok, const std::string& label, const std::string& detail = "") {
    g_total++;
    if (ok) g_pass++;
    std::cout << (ok ? "PASS " : "FAIL ") << label << "\n";
    if (!ok && !detail.empty()) std::cout << "     " << detail << "\n";
}

static std::string readFile(const std::string& path) {
    std::ifstream in(path);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static std::string oneLine(std::string s) {
    std::replace(s.begin(), s.end(), '\n', '|');
    return s;
}

static std::vector<std::string> filesIn(const std::string& dir, const std::string& ext) {
    std::vector<std::string> out;
    if (!fs::exists(dir)) return out;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.path().extension() == ext) out.push_back(e.path().string());
    std::sort(out.begin(), out.end());
    return out;
}

// What `ambulance <file> <algo>` prints.
static std::string runCase(const std::string& path, const std::string& algo) {
    City city;
    std::string error;
    if (!loadCity(path, city, error)) return "ERROR: " + error + "\n";
    return runDispatch(city, algo);
}

static void addRoad(City& c, int u, int v, int w) {
    c.adj[u].push_back({v, w});
    c.adj[v].push_back({u, w});
}

static City emptyCity(int n) {
    City c;
    c.n = n;
    c.adj.assign(n, {});
    c.incident = 0;
    return c;
}

// ---------------------------------------------------------------- Part A
static void partA(const std::string& dir) {
    std::cout << "\n== Part A: case files x 4 algorithms ==\n";
    for (const std::string& c : filesIn(dir, ".txt")) {
        std::string expected = readFile(c.substr(0, c.size() - 4) + ".expected");
        std::string name = fs::path(c).stem().string();
        for (const char* algo : {"array", "heap", "bellman", "floyd"}) {
            std::string actual = runCase(c, algo);
            check(actual == expected, std::string(algo) + "  " + name,
                  "expected: " + oneLine(expected) + "   actual: " + oneLine(actual));
        }
    }
    std::string missing = dir + "/does_not_exist.txt";
    check(runCase(missing, "array") == "ERROR: cannot open file: " + missing + "\n", "array  missing_file");
}

// ---------------------------------------------------------------- Part B
static void partB(const std::string& dir) {
    std::cout << "\n== Part B: incident list files ==\n";
    // Each file's first comment line says what loadIncidents should return.
    for (const std::string& f : filesIn(dir, ".txt")) {
        std::string expected = readFile(f.substr(0, f.size() - 4) + ".expected");
        std::vector<int> incidents;
        std::string error, actual;
        if (loadIncidents(f, 10, incidents, error)) {
            actual = "OK";
            for (int j : incidents) actual += " " + std::to_string(j);
            actual += "\n";
        } else {
            actual = "ERROR: " + error + "\n";
        }
        check(actual == expected, fs::path(f).stem().string(),
              "expected: " + oneLine(expected) + "   actual: " + oneLine(actual));
    }
}

// ---------------------------------------------------------------- Part C
static void partC() {
    std::cout << "\n== Part C: allocation cases ==\n";

    // C1: the greedy trap. Patient A (junction 0) is close to both hospitals;
    // patient B (junction 1) can only reach hospital H1 in time.
    // Greedy gives H1 to A, so B is stranded. Matching sends A to H2 instead.
    {
        City c = emptyCity(4);
        addRoad(c, 0, 2, 5);    // A - H1
        addRoad(c, 0, 3, 10);   // A - H2
        addRoad(c, 1, 2, 5);    // B - H1
        addRoad(c, 1, 3, 100);  // B - H2 (too slow; via H1 and A it is 20, still over the limit)
        c.hospitals = {{2, 1}, {3, 1}};
        std::vector<int> inc = {0, 1};
        auto eta = buildEtaTable(c, inc);
        AllocationResult g = greedyAllocate(c, inc, eta, 15);
        AllocationResult m = matchingAllocate(c, inc, eta, 15);
        check(g.served == 1 && g.rows[1].hospital == -1, "C1 greedy strands patient B",
              "greedy served " + std::to_string(g.served));
        check(m.served == 2 && m.rows[0].hospital == 1 && m.rows[1].hospital == 0, "C1 matching serves both",
              "matching served " + std::to_string(m.served));
        check(m.totalEta == 15, "C1 matching total ETA is 10 + 5 = 15");
    }
    // C2: one hospital with 2 beds, 3 patients: only 2 can be served.
    {
        City c = emptyCity(4);
        addRoad(c, 0, 3, 1);
        addRoad(c, 1, 3, 2);
        addRoad(c, 2, 3, 3);
        c.hospitals = {{3, 2}};
        std::vector<int> inc = {0, 1, 2};
        auto eta = buildEtaTable(c, inc);
        check(greedyAllocate(c, inc, eta, 60).served == 2, "C2 greedy respects 2 beds");
        check(matchingAllocate(c, inc, eta, 60).served == 2, "C2 matching respects 2 beds");
    }
    // C3: a patient with no road to any hospital is never served.
    {
        City c = emptyCity(3);
        addRoad(c, 0, 1, 4);
        c.hospitals = {{1, 5}};
        std::vector<int> inc = {0, 2};
        auto eta = buildEtaTable(c, inc);
        AllocationResult m = matchingAllocate(c, inc, eta, INF - 1);
        check(m.served == 1 && m.rows[1].hospital == -1, "C3 unreachable patient not served");
    }
    // C4: limit 0 serves only a patient already at a hospital.
    {
        City c = emptyCity(2);
        addRoad(c, 0, 1, 1);
        c.hospitals = {{1, 5}};
        std::vector<int> inc = {0, 1};
        auto eta = buildEtaTable(c, inc);
        AllocationResult m = matchingAllocate(c, inc, eta, 0);
        check(m.served == 1 && m.rows[1].hospital == 0, "C4 limit 0 serves only the patient at the hospital");
    }
    // C5: no hospitals at all.
    {
        City c = emptyCity(2);
        addRoad(c, 0, 1, 1);
        std::vector<int> inc = {0, 1};
        auto eta = buildEtaTable(c, inc);
        check(greedyAllocate(c, inc, eta, 60).served == 0 && matchingAllocate(c, inc, eta, 60).served == 0,
              "C5 no hospitals, nobody served");
    }
    // C6: hospital with 0 beds is ignored even if it is the closest.
    {
        City c = emptyCity(3);
        addRoad(c, 0, 1, 1);
        addRoad(c, 0, 2, 9);
        c.hospitals = {{1, 0}, {2, 1}};
        std::vector<int> inc = {0};
        auto eta = buildEtaTable(c, inc);
        AllocationResult m = matchingAllocate(c, inc, eta, 60);
        check(m.rows[0].hospital == 1 && m.rows[0].eta == 9, "C6 full hospital skipped");
    }
}

// ---------------------------------------------------------------- Part D
// A route is valid if it starts at src, ends at target, uses real roads, and
// its total time equals dist[target].
static bool routeValid(const City& c, int src, int target, const std::vector<int>& route, long long expected) {
    if (route.empty() || route.front() != src || route.back() != target) return false;
    long long total = 0;
    for (size_t i = 0; i + 1 < route.size(); i++) {
        long long best = INF;
        for (const Edge& e : c.adj[route[i]])
            if (e.to == route[i + 1]) best = std::min(best, (long long)e.minutes);
        if (best == INF) return false;
        total += best;
    }
    return total == expected;
}

static void partD() {
    std::cout << "\n== Part D: 300 random cities, all algorithms agree, routes valid ==\n";
    std::mt19937 rng(2026);
    int agreeFail = 0, routeFail = 0;
    for (int t = 0; t < 300; t++) {
        int n = std::uniform_int_distribution<int>(1, 40)(rng);
        int m = std::uniform_int_distribution<int>(0, 3 * n)(rng);  // may be disconnected
        City c = emptyCity(n);
        std::uniform_int_distribution<int> node(0, n - 1), w(0, 20);  // includes 0-minute roads and self-loops
        for (int i = 0; i < m; i++) addRoad(c, node(rng), node(rng), w(rng));
        int src = node(rng);

        std::vector<long long> ref;
        std::vector<int> refParent;
        dijkstraArray(c, src, ref, refParent);
        for (const char* algo : {"heap", "bellman", "floyd"}) {
            std::vector<long long> dist;
            std::vector<int> parent;
            std::string error;
            computeRoutes(c, src, algo, dist, parent, error);
            if (dist != ref) agreeFail++;
            for (int v = 0; v < n; v++)
                if (dist[v] != INF && !routeValid(c, src, v, buildRoute(parent, v), dist[v])) routeFail++;
        }
        for (int v = 0; v < n; v++)
            if (ref[v] != INF && !routeValid(c, src, v, buildRoute(refParent, v), ref[v])) routeFail++;
    }
    check(agreeFail == 0, "D1 heap, Bellman-Ford and Floyd-Warshall match array Dijkstra on all 300 cities",
          std::to_string(agreeFail) + " disagreements");
    check(routeFail == 0, "D2 every route is a real path whose length equals the reported ETA",
          std::to_string(routeFail) + " bad routes");
}

// ---------------------------------------------------------------- Part E
// Brute force: try every hospital (or none) for every patient. Exponential,
// only for tiny inputs, but obviously correct, so it is a trustworthy oracle.
static int bruteForceMax(const std::vector<std::vector<long long>>& eta, std::vector<int> beds, long long limit) {
    int I = (int)eta.size(), H = (int)beds.size(), best = 0;
    std::function<void(int, int)> go = [&](int i, int served) {
        if (i == I) {
            best = std::max(best, served);
            return;
        }
        go(i + 1, served);  // patient i not served
        for (int h = 0; h < H; h++)
            if (beds[h] > 0 && eta[i][h] <= limit) {
                beds[h]--;
                go(i + 1, served + 1);
                beds[h]++;
            }
    };
    go(0, 0);
    return best;
}

// Plan is valid if no hospital exceeds its beds and every served patient is within the limit.
static bool planValid(const AllocationResult& r, const std::vector<std::vector<long long>>& eta,
                      std::vector<int> beds, long long limit) {
    for (size_t i = 0; i < r.rows.size(); i++) {
        int h = r.rows[i].hospital;
        if (h == -1) continue;
        if (--beds[h] < 0 || eta[i][h] > limit || r.rows[i].eta != eta[i][h]) return false;
    }
    return true;
}

static void partE() {
    std::cout << "\n== Part E: 500 random allocations vs brute-force oracle ==\n";
    std::mt19937 rng(99);
    int notMax = 0, greedyAbove = 0, invalid = 0, greedyWorse = 0;
    for (int t = 0; t < 500; t++) {
        int I = std::uniform_int_distribution<int>(1, 7)(rng);
        int H = std::uniform_int_distribution<int>(1, 4)(rng);
        City c = emptyCity(H);  // only the hospital list matters here
        std::vector<int> beds;
        for (int h = 0; h < H; h++) {
            int b = std::uniform_int_distribution<int>(0, 2)(rng);
            c.hospitals.push_back({h, b});
            beds.push_back(b);
        }
        std::vector<std::vector<long long>> eta(I, std::vector<long long>(H));
        for (auto& row : eta)
            for (auto& x : row) x = std::uniform_int_distribution<int>(0, 9)(rng) == 0 ? INF : std::uniform_int_distribution<int>(1, 100)(rng);
        std::vector<int> inc(I, 0);
        long long limit = std::uniform_int_distribution<int>(10, 100)(rng);

        int best = bruteForceMax(eta, beds, limit);
        AllocationResult g = greedyAllocate(c, inc, eta, limit);
        AllocationResult m = matchingAllocate(c, inc, eta, limit);
        if (m.served != best) notMax++;
        if (g.served > best) greedyAbove++;
        if (g.served < best) greedyWorse++;
        if (!planValid(g, eta, beds, limit) || !planValid(m, eta, beds, limit)) invalid++;
    }
    check(notMax == 0, "E1 matching always serves the maximum possible (equals brute force)",
          std::to_string(notMax) + " cases below the maximum");
    check(invalid == 0, "E2 every plan respects beds and the time limit", std::to_string(invalid) + " invalid plans");
    check(greedyAbove == 0, "E3 greedy never beats the maximum (sanity)");
    std::cout << "     note: greedy served fewer than the maximum in " << greedyWorse << " of 500 cases\n";
}

// ---------------------------------------------------------------- Part F
static void partF() {
    std::cout << "\n== Part F: stress test ==\n";
    std::mt19937 rng(5);
    City c = randomCity(100000, 400000, 50, rng);
    std::vector<long long> dist;
    std::vector<int> parent;
    auto start = std::chrono::steady_clock::now();
    dijkstraHeap(c, 0, dist, parent);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    bool allReached = std::find(dist.begin(), dist.end(), INF) == dist.end();
    check(allReached, "F1 100,000 junctions / 400,000 roads: every junction reached");
    check(ms < 2000, "F2 heap Dijkstra finishes in under 2 seconds (took " + std::to_string((int)ms) + " ms)");
    std::string out = runDispatch(c, "heap");
    check(out.rfind("HOSPITAL", 0) == 0, "F3 a hospital is chosen on the large city");
}

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "tests/cases";
    partA(dir);
    partB(fs::path(dir).parent_path().string() + "/incident_cases");
    partC();
    partD();
    partE();
    partF();
    std::cout << "\n" << g_pass << " / " << g_total << " passed\n";
    return g_pass == g_total ? 0 : 1;
}
