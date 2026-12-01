// graph.cpp - loads and validates a city file.
#include "graph.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

// Collects every number in the file, ignoring anything after a '#' on a line.
static bool readTokens(const std::string& path, std::vector<long long>& nums, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "cannot open file: " + path;
        return false;
    }
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        lineNo++;
        size_t hash = line.find('#');
        if (hash != std::string::npos) line = line.substr(0, hash);
        std::istringstream ss(line);
        std::string word;
        while (ss >> word) {
            try {
                size_t used = 0;
                long long v = std::stoll(word, &used);
                if (used != word.size()) throw std::invalid_argument("junk");
                nums.push_back(v);
            } catch (...) {
                error = "line " + std::to_string(lineNo) + ": not a number: " + word;
                return false;
            }
        }
    }
    return true;
}

bool loadCity(const std::string& path, City& city, std::string& error) {
    std::vector<long long> t;
    if (!readTokens(path, t, error)) return false;

    size_t pos = 0;
    auto next = [&](long long& out, const char* what) {
        if (pos >= t.size()) {
            error = std::string("file ended early, expected ") + what;
            return false;
        }
        out = t[pos++];
        return true;
    };

    long long n, m;
    if (!next(n, "number of junctions") || !next(m, "number of roads")) return false;
    if (n < 1 || n > 1000000) { error = "number of junctions must be between 1 and 1000000"; return false; }
    if (m < 0) { error = "number of roads cannot be negative"; return false; }

    city = City();
    city.n = (int)n;
    city.adj.assign(city.n, {});

    for (long long i = 0; i < m; i++) {
        long long u, v, w;
        if (!next(u, "road start") || !next(v, "road end") || !next(w, "road minutes")) return false;
        if (u < 0 || u >= n || v < 0 || v >= n) {
            error = "road " + std::to_string(i + 1) + " uses a junction outside 0.." + std::to_string(n - 1);
            return false;
        }
        // Dijkstra is only correct for non-negative weights, so reject negatives here.
        if (w < 0) { error = "road " + std::to_string(i + 1) + " has negative travel time"; return false; }
        if (w > 1000000000) { error = "road " + std::to_string(i + 1) + " travel time is too large"; return false; }
        city.adj[u].push_back({(int)v, (int)w});
        city.adj[v].push_back({(int)u, (int)w});  // roads are two-way
    }

    long long h;
    if (!next(h, "number of hospitals")) return false;
    if (h < 0) { error = "number of hospitals cannot be negative"; return false; }
    for (long long i = 0; i < h; i++) {
        long long node, beds;
        if (!next(node, "hospital junction") || !next(beds, "hospital free beds")) return false;
        if (node < 0 || node >= n) { error = "hospital " + std::to_string(i + 1) + " is on a junction that does not exist"; return false; }
        if (beds < 0) { error = "hospital " + std::to_string(i + 1) + " has negative free beds"; return false; }
        city.hospitals.push_back({(int)node, (int)beds});
    }

    long long inc;
    if (!next(inc, "incident junction")) return false;
    if (inc < 0 || inc >= n) { error = "incident junction does not exist"; return false; }
    city.incident = (int)inc;

    if (pos != t.size()) { error = "extra numbers at the end of the file"; return false; }
    return true;
}

bool loadIncidents(const std::string& path, int n, std::vector<int>& incidents, std::string& error) {
    std::vector<long long> t;
    if (!readTokens(path, t, error)) return false;
    if (t.empty()) { error = "incident file is empty"; return false; }
    long long k = t[0];
    if (k < 1) { error = "number of incidents must be at least 1"; return false; }
    if ((long long)t.size() - 1 != k) {
        error = "expected " + std::to_string(k) + " incident junctions, found " + std::to_string(t.size() - 1);
        return false;
    }
    incidents.clear();
    for (long long i = 1; i <= k; i++) {
        if (t[i] < 0 || t[i] >= n) { error = "incident " + std::to_string(i) + " is on a junction that does not exist"; return false; }
        incidents.push_back((int)t[i]);
    }
    return true;
}
