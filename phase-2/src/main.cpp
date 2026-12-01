// main.cpp - Ambulance Dispatch System.
//
//   ambulance                      interactive menu (Phase II product)
//   ambulance <city-file> [algo]   one-shot answer, same as Phase I
//                                  algo: array | heap | bellman | floyd
//   ambulance --echo               menu that also prints what was typed
//                                  (used to record demo transcripts from a file)
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "allocation.h"
#include "benchmark.h"
#include "core.h"
#include "dispatch.h"
#include "dp.h"
#include "graph.h"

namespace {

bool g_echo = false;

// ---------- input helpers: every value typed by the user is validated ----------

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nInput ended. Goodbye.\n";
        std::exit(0);
    }
    // Trim spaces and a Windows '\r'.
    size_t a = line.find_first_not_of(" \t\r"), b = line.find_last_not_of(" \t\r");
    line = (a == std::string::npos) ? "" : line.substr(a, b - a + 1);
    if (g_echo) std::cout << line << "\n";
    return line;
}

bool parseLong(const std::string& s, long long& out) {
    if (s.empty()) return false;
    try {
        size_t used = 0;
        out = std::stoll(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

// Asks until the user types a whole number in [lo, hi].
// If allowDefault is true, pressing Enter returns `def`.
long long readNumber(const std::string& prompt, long long lo, long long hi, bool allowDefault = false,
                     long long def = 0) {
    while (true) {
        std::string s = readLine(prompt);
        if (s.empty() && allowDefault) return def;
        long long v;
        if (!parseLong(s, v)) {
            std::cout << "  Please type a whole number.\n";
        } else if (v < lo || v > hi) {
            std::cout << "  Please type a number from " << lo << " to " << hi << ".\n";
        } else {
            return v;
        }
    }
}

bool readYesNo(const std::string& prompt) {
    while (true) {
        std::string s = readLine(prompt + " (y/n): ");
        if (s == "y" || s == "Y") return true;
        if (s == "n" || s == "N") return false;
        std::cout << "  Please type y or n.\n";
    }
}

// ---------- shared state ----------

struct AppState {
    City city;
    bool loaded = false;
    std::string cityPath;
    std::vector<std::string> lastCsv;  // last result, for option 9
};

const char* ALGO_KEYS[] = {"array", "heap", "bellman", "floyd"};
const char* ALGO_NAMES[] = {"Dijkstra (array)  O(V^2)", "Dijkstra (heap)   O((V+E) log V)",
                            "Bellman-Ford      O(V*E)", "Floyd-Warshall    O(V^3)"};

std::string algoLabel(const std::string& key) {
    for (int i = 0; i < 4; i++)
        if (key == ALGO_KEYS[i]) return ALGO_NAMES[i];
    return key;
}

long long roadCount(const City& c) {
    long long m = 0;
    for (const auto& list : c.adj) m += list.size();
    return m / 2;
}

bool needCity(const AppState& s) {
    if (!s.loaded) std::cout << "  No city loaded yet. Use option 1 (load) or 7 (generate) first.\n";
    return s.loaded;
}

std::string joinRoute(const std::vector<int>& route, const std::string& sep) {
    std::string out;
    for (size_t i = 0; i < route.size(); i++) out += (i ? sep : "") + std::to_string(route[i]);
    return out;
}

double msSince(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

// ---------- menu actions ----------

void loadCityAction(AppState& s) {
    std::string path = readLine("City file path: ");
    City c;
    std::string error;
    if (!loadCity(path, c, error)) {
        std::cout << "  Could not load: " << error << "\n";
        return;
    }
    s.city = c;
    s.loaded = true;
    s.cityPath = path;
    std::cout << "  Loaded " << c.n << " junctions, " << roadCount(c) << " roads, " << c.hospitals.size()
              << " hospitals.\n";
}

void showCityAction(const AppState& s) {
    if (!needCity(s)) return;
    const City& c = s.city;
    std::cout << "\n  File: " << s.cityPath << "\n";
    std::cout << "  Junctions: " << c.n << "   Roads: " << roadCount(c) << "   Default incident: " << c.incident
              << "\n\n";
    std::printf("  %-5s %-10s %-10s\n", "#", "Junction", "Free beds");
    for (size_t i = 0; i < c.hospitals.size(); i++)
        std::printf("  %-5zu %-10d %-10d%s\n", i + 1, c.hospitals[i].node, c.hospitals[i].freeBeds,
                    c.hospitals[i].freeBeds == 0 ? "  (FULL)" : "");
    if (c.hospitals.empty()) std::cout << "  (no hospitals)\n";
}

std::string chooseAlgorithm() {
    std::cout << "  Algorithm:\n";
    for (int i = 0; i < 4; i++) std::cout << "    " << i + 1 << ". " << ALGO_NAMES[i] << "\n";
    return ALGO_KEYS[readNumber("  Choice [Enter = 2]: ", 1, 4, true, 2) - 1];
}

void dispatchAction(AppState& s) {
    if (!needCity(s)) return;
    City& c = s.city;
    int src = (int)readNumber("Incident junction (0-" + std::to_string(c.n - 1) + ") [Enter = " +
                                  std::to_string(c.incident) + "]: ",
                              0, c.n - 1, true, c.incident);
    std::string algo = chooseAlgorithm();

    std::vector<long long> dist;
    std::vector<int> parent;
    std::string error;
    g_opCount = 0;
    auto start = std::chrono::steady_clock::now();
    bool ok = computeRoutes(c, src, algo, dist, parent, error);
    double ms = msSince(start);
    if (!ok) {
        std::cout << "  " << error << ". Pick another algorithm.\n";
        return;
    }
    int h = chooseHospital(c, dist);

    std::cout << "\n  ------------------- DISPATCH -------------------\n";
    std::cout << "  Incident at junction " << src << "\n";
    std::cout << "  Algorithm: " << algoLabel(algo) << "\n";
    std::printf("  Computed in %.3f ms, %lld operations\n", ms, g_opCount);

    s.lastCsv = {"incident,algorithm,hospital_junction,eta_minutes,route,ms,operations"};
    if (h < 0) {
        int reachable = 0;
        for (const Hospital& hp : c.hospitals)
            if (dist[hp.node] != INF) reachable++;
        std::cout << "  RESULT: no hospital can take this patient.\n";
        if (c.hospitals.empty()) std::cout << "  Reason: the city has no hospitals.\n";
        else if (reachable == 0) std::cout << "  Reason: no road connects the incident to any hospital.\n";
        else std::cout << "  Reason: all " << reachable << " reachable hospitals are full.\n";
        std::cout << "  ------------------------------------------------\n";
        s.lastCsv.push_back(std::to_string(src) + "," + algo + ",none,,," + std::to_string(ms) + "," +
                            std::to_string(g_opCount));
        return;
    }

    Hospital& hp = c.hospitals[h];
    std::vector<int> route = buildRoute(parent, hp.node);
    std::cout << "  Send to hospital at junction " << hp.node << " (" << hp.freeBeds << " free bed(s))\n";
    std::cout << "  ETA: " << dist[hp.node] << " minutes\n";
    std::cout << "  Route: " << joinRoute(route, " -> ") << "\n";
    std::cout << "  ------------------------------------------------\n";
    s.lastCsv.push_back(std::to_string(src) + "," + algo + "," + std::to_string(hp.node) + "," +
                        std::to_string(dist[hp.node]) + "," + joinRoute(route, " ") + "," + std::to_string(ms) +
                        "," + std::to_string(g_opCount));

    if (readYesNo("  Admit the patient (uses one bed)?")) {
        hp.freeBeds--;
        std::cout << "  Admitted. Hospital at junction " << hp.node << " now has " << hp.freeBeds
                  << " free bed(s).\n";
    }
}

void allocateAction(AppState& s) {
    if (!needCity(s)) return;
    City& c = s.city;
    std::vector<int> incidents;
    std::cout << "  1. Read incidents from a file\n  2. Type them in\n";
    if (readNumber("  Choice: ", 1, 2) == 1) {
        std::string path = readLine("  Incident file path: ");
        std::string error;
        if (!loadIncidents(path, c.n, incidents, error)) {
            std::cout << "  Could not load: " << error << "\n";
            return;
        }
    } else {
        int k = (int)readNumber("  How many patients (1-1000)? ", 1, 1000);
        for (int i = 0; i < k; i++)
            incidents.push_back((int)readNumber("  Patient " + std::to_string(i + 1) + " junction: ", 0, c.n - 1));
    }
    long long limit = readNumber("  Time limit in minutes (-1 = no limit) [Enter = 60]: ", -1, 1000000000, true, 60);
    if (limit < 0) limit = INF - 1;

    auto eta = buildEtaTable(c, incidents);
    AllocationResult g = greedyAllocate(c, incidents, eta, limit);
    AllocationResult m = matchingAllocate(c, incidents, eta, limit);

    auto cell = [&](const Assignment& a) {
        if (a.hospital == -1) return std::string("NOT SERVED");
        return "J" + std::to_string(c.hospitals[a.hospital].node) + ", " + std::to_string(a.eta) + " min";
    };
    auto junction = [&](const Assignment& a) {
        return a.hospital == -1 ? std::string("none") : std::to_string(c.hospitals[a.hospital].node);
    };
    auto minutes = [&](const Assignment& a) { return a.hospital == -1 ? std::string("") : std::to_string(a.eta); };

    std::cout << "\n";
    std::printf("  %-4s %-10s | %-20s | %-20s\n", "#", "Incident", "Greedy", "Max matching");
    std::cout << "  ---------------------------------------------------------------\n";
    s.lastCsv = {"patient,incident_junction,greedy_hospital,greedy_eta,matching_hospital,matching_eta"};
    for (size_t i = 0; i < incidents.size(); i++) {
        std::printf("  %-4zu J%-9d | %-20s | %-20s\n", i + 1, incidents[i], cell(g.rows[i]).c_str(),
                    cell(m.rows[i]).c_str());
        s.lastCsv.push_back(std::to_string(i + 1) + "," + std::to_string(incidents[i]) + "," + junction(g.rows[i]) +
                            "," + minutes(g.rows[i]) + "," + junction(m.rows[i]) + "," + minutes(m.rows[i]));
    }
    std::cout << "  ---------------------------------------------------------------\n";
    std::string total = std::to_string(incidents.size());
    std::printf("  %-15s | %-20s | %-20s\n", "Summary", ("served " + std::to_string(g.served) + " of " + total).c_str(),
                ("served " + std::to_string(m.served) + " of " + total).c_str());
    std::printf("  %-15s | %-20s | %-20s\n", "", ("total ETA " + std::to_string(g.totalEta)).c_str(),
                ("total ETA " + std::to_string(m.totalEta)).c_str());
    if (m.served > g.served)
        std::cout << "\n  Matching serves " << m.served - g.served
                  << " more patient(s): greedy gave early patients beds that later patients needed.\n";
    else
        std::cout << "\n  Both strategies serve the same number of patients here.\n";

    if (m.served > 0 && readYesNo("  Apply the matching plan (reduce beds)?")) {
        for (const Assignment& a : m.rows)
            if (a.hospital != -1) c.hospitals[a.hospital].freeBeds--;
        std::cout << "  Beds updated.\n";
    }
}

void compareAction(AppState& s) {
    if (!needCity(s)) return;
    const City& c = s.city;
    long long m = roadCount(c);
    std::cout << "\n  Comparing all algorithms from incident junction " << c.incident << " (V=" << c.n << ", E=" << m
              << ")\n\n";
    std::printf("  %-34s %12s %14s %10s %8s\n", "Algorithm", "Time (ms)", "Operations", "Best ETA", "Agrees");
    s.lastCsv = {"algorithm,ms,operations,best_eta,agrees_with_heap"};

    std::vector<long long> reference;
    std::vector<int> referenceParent;
    dijkstraHeap(c, c.incident, reference, referenceParent);
    for (int i = 0; i < 4; i++) {
        std::string algo = ALGO_KEYS[i];
        // Skip runs that would take far too long on big cities.
        bool tooBig = (algo == "array" && c.n > 50000) || (algo == "bellman" && (double)c.n * m > 6e9) ||
                      (algo == "floyd" && c.n > FLOYD_MAX_JUNCTIONS);
        if (tooBig) {
            std::printf("  %-34s %12s\n", ALGO_NAMES[i], "skipped (city too large)");
            continue;
        }
        std::vector<long long> dist;
        std::vector<int> parent;
        std::string error;
        g_opCount = 0;
        auto start = std::chrono::steady_clock::now();
        computeRoutes(c, c.incident, algo, dist, parent, error);
        double ms = msSince(start);
        int h = chooseHospital(c, dist);
        std::string eta = h < 0 ? "none" : std::to_string(dist[c.hospitals[h].node]);
        bool agrees = dist == reference;
        std::printf("  %-34s %12.3f %14lld %10s %8s\n", ALGO_NAMES[i], ms, g_opCount, eta.c_str(),
                    agrees ? "yes" : "NO");
        s.lastCsv.push_back(algo + "," + std::to_string(ms) + "," + std::to_string(g_opCount) + "," + eta + "," +
                            (agrees ? "yes" : "no"));
    }
    std::cout << "\n  'Agrees' = same shortest time to every junction as Dijkstra (heap).\n";
}

void updateBedsAction(AppState& s) {
    if (!needCity(s)) return;
    City& c = s.city;
    if (c.hospitals.empty()) {
        std::cout << "  This city has no hospitals.\n";
        return;
    }
    showCityAction(s);
    int idx = (int)readNumber("Hospital # to update: ", 1, (long long)c.hospitals.size()) - 1;
    c.hospitals[idx].freeBeds = (int)readNumber("New number of free beds (0-100000): ", 0, 100000);
    std::cout << "  Hospital at junction " << c.hospitals[idx].node << " now has " << c.hospitals[idx].freeBeds
              << " free beds.\n";
}

void generateAction(AppState& s) {
    int n = (int)readNumber("Junctions (2-200000): ", 2, 200000);
    int perJunction = (int)readNumber("Average roads per junction (2-20) [Enter = 4]: ", 2, 20, true, 4);
    int hospitals = (int)readNumber("Hospitals (0-1000) [Enter = 10]: ", 0, 1000, true, 10);
    int seed = (int)readNumber("Random seed [Enter = 42]: ", 0, 1000000000, true, 42);
    std::string path = readLine("Save as (file path): ");
    if (path.empty()) {
        std::cout << "  A file name is needed.\n";
        return;
    }
    std::mt19937 rng(seed);
    long long m = std::max<long long>(n - 1, (long long)n * perJunction / 2);
    City c = randomCity(n, m, hospitals, rng);
    std::string error;
    if (!writeCityFile(c, path, error)) {
        std::cout << "  " << error << "\n";
        return;
    }
    std::cout << "  Wrote " << path << " (" << n << " junctions, " << m << " roads, " << hospitals << " hospitals).\n";
    if (readYesNo("  Load it now?")) {
        s.city = c;
        s.loaded = true;
        s.cityPath = path;
        std::cout << "  Loaded.\n";
    }
}

void benchmarkAction() {
    bool quick = readNumber("1. Quick (a few seconds)  2. Full (about a minute) [Enter = 1]: ", 1, 2, true, 1) == 1;
    std::string dir = readLine("Folder for CSV files [Enter = results]: ");
    if (dir.empty()) dir = "results";
    if (!runAllExperiments(dir, quick))
        std::cout << "  Could not write into folder '" << dir << "'. Create it first.\n";
    else
        std::cout << "\n  CSV files written to " << dir << "/\n";
}

void exportAction(const AppState& s) {
    if (s.lastCsv.empty()) {
        std::cout << "  Nothing to export yet. Run option 3, 4 or 5 first.\n";
        return;
    }
    std::string path = readLine("Export to (file path, e.g. result.csv): ");
    std::ofstream out(path);
    if (!out) {
        std::cout << "  Cannot write " << path << "\n";
        return;
    }
    for (const std::string& line : s.lastCsv) out << line << "\n";
    std::cout << "  Saved " << s.lastCsv.size() - 1 << " row(s) to " << path << "\n";
}

void runMenu() {
    AppState s;
    while (true) {
        std::cout << "\n==================== AMBULANCE DISPATCH SYSTEM ====================\n";
        if (s.loaded)
            std::cout << "City: " << s.cityPath << "  (" << s.city.n << " junctions, " << roadCount(s.city)
                      << " roads, " << s.city.hospitals.size() << " hospitals)\n";
        else
            std::cout << "City: none loaded\n";
        std::cout << "  1. Load city file\n"
                     "  2. Show city and hospital beds\n"
                     "  3. Dispatch one incident\n"
                     "  4. Allocate many patients (greedy vs matching)\n"
                     "  5. Compare all shortest-path algorithms\n"
                     "  6. Update hospital beds\n"
                     "  7. Generate a random city\n"
                     "  8. Run benchmark experiments\n"
                     "  9. Export last result to CSV\n"
                     "  0. Exit\n";
        switch (readNumber("Choose an option: ", 0, 9)) {
            case 1: loadCityAction(s); break;
            case 2: showCityAction(s); break;
            case 3: dispatchAction(s); break;
            case 4: allocateAction(s); break;
            case 5: compareAction(s); break;
            case 6: updateBedsAction(s); break;
            case 7: generateAction(s); break;
            case 8: benchmarkAction(); break;
            case 9: exportAction(s); break;
            case 0: std::cout << "Goodbye.\n"; return;
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 1 || (argc == 2 && std::string(argv[1]) == "--echo")) {
        g_echo = argc == 2;
        runMenu();
        return 0;
    }
    if (argc > 3) {
        std::cout << "Usage: ambulance                      (menu)\n"
                     "       ambulance <city-file> [array|heap|bellman|floyd]\n";
        return 1;
    }
    std::string algo = argc == 3 ? argv[2] : "array";
    if (!isKnownAlgorithm(algo)) {
        std::cout << "ERROR: algorithm must be array, heap, bellman or floyd\n";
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
