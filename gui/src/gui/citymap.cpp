// citymap.cpp - positions and names for drawing a city.
#include "citymap.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <functional>
#include <numeric>
#include <random>
#include <sstream>

namespace {

// Scales positions so they fill 0..1 in both directions (keeps the aspect ratio).
void normalise(std::vector<Pt>& pos) {
    if (pos.empty()) return;
    float minX = pos[0].x, maxX = pos[0].x, minY = pos[0].y, maxY = pos[0].y;
    for (const Pt& p : pos) {
        minX = std::min(minX, p.x), maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y), maxY = std::max(maxY, p.y);
    }
    float span = std::max(std::max(maxX - minX, maxY - minY), 1e-6f);
    float offX = (span - (maxX - minX)) / 2, offY = (span - (maxY - minY)) / 2;
    for (Pt& p : pos) p = {(p.x - minX + offX) / span, (p.y - minY + offY) / span};
}

// Reads "<count>" then "x y name..." lines; '#' starts a comment line.
bool readLayout(const std::string& path, int n, std::vector<Pt>& pos, std::vector<std::string>& names) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    int count = -1;
    pos.clear();
    names.clear();
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t a = line.find_first_not_of(" \t");
        if (a == std::string::npos || line[a] == '#') continue;
        std::istringstream ss(line);
        if (count < 0) {
            if (!(ss >> count) || count != n) return false;  // layout is for a different city
            continue;
        }
        float x, y;
        if (!(ss >> x >> y)) return false;
        std::string name;
        std::getline(ss, name);
        size_t b = name.find_first_not_of(" \t");
        name = (b == std::string::npos) ? "J" + std::to_string(pos.size()) : name.substr(b);
        pos.push_back({x, y});
        names.push_back(name);
    }
    return (int)pos.size() == n;
}

}  // namespace

void forceLayout(const City& city, std::vector<Pt>& pos) {
    int n = city.n;
    pos.assign(n, {0.5f, 0.5f});
    if (n <= 1) return;
    // Start on a circle so the result is the same every run.
    for (int v = 0; v < n; v++) {
        float a = 6.2831853f * v / n;
        pos[v] = {0.5f + 0.4f * std::cos(a), 0.5f + 0.4f * std::sin(a)};
    }
    float k = std::sqrt(1.0f / n);  // ideal distance between junctions
    float temp = 0.1f;
    std::vector<Pt> disp(n);
    for (int it = 0; it < 300; it++) {
        std::fill(disp.begin(), disp.end(), Pt{0, 0});
        for (int u = 0; u < n; u++)  // every pair pushes apart: k^2 / d
            for (int v = u + 1; v < n; v++) {
                float dx = pos[u].x - pos[v].x, dy = pos[u].y - pos[v].y;
                float d = std::max(std::sqrt(dx * dx + dy * dy), 1e-4f);
                float f = k * k / d;
                disp[u].x += dx / d * f, disp[u].y += dy / d * f;
                disp[v].x -= dx / d * f, disp[v].y -= dy / d * f;
            }
        for (int u = 0; u < n; u++)  // roads pull together: d^2 / k
            for (const Edge& e : city.adj[u]) {
                if (e.to <= u) continue;
                int v = e.to;
                float dx = pos[u].x - pos[v].x, dy = pos[u].y - pos[v].y;
                float d = std::max(std::sqrt(dx * dx + dy * dy), 1e-4f);
                float f = d * d / k;
                disp[u].x -= dx / d * f, disp[u].y -= dy / d * f;
                disp[v].x += dx / d * f, disp[v].y += dy / d * f;
            }
        for (int v = 0; v < n; v++) {  // move, but never more than the temperature
            float d = std::max(std::sqrt(disp[v].x * disp[v].x + disp[v].y * disp[v].y), 1e-6f);
            float step = std::min(d, temp);
            pos[v].x += disp[v].x / d * step;
            pos[v].y += disp[v].y / d * step;
        }
        temp *= 0.985f;  // cool down so the layout settles
    }
    normalise(pos);
}

bool loadCityMap(const std::string& path, CityMap& out, std::string& error) {
    CityMap m;
    if (!loadCity(path, m.city, error)) return false;
    m.sourceFile = path;
    size_t slash = path.find_last_of("/\\");
    std::string file = slash == std::string::npos ? path : path.substr(slash + 1);
    m.title = file;

    std::string base = path.substr(0, path.find_last_of('.'));
    if (!readLayout(base + ".layout", m.city.n, m.pos, m.names)) {
        m.names.clear();
        for (int v = 0; v < m.city.n; v++) m.names.push_back("J" + std::to_string(v));
        if (m.city.n <= 400) forceLayout(m.city, m.pos);
        else m.pos.assign(m.city.n, {0.5f, 0.5f});  // too big to draw; the GUI says so
    }
    normalise(m.pos);
    out = m;
    return true;
}

CityMap randomGridCity(int n, int hospitals, unsigned seed) {
    std::mt19937 rng(seed);
    int cols = (int)std::ceil(std::sqrt(n * 1.4));
    CityMap m;
    m.city.n = n;
    m.city.adj.assign(n, {});
    std::uniform_real_distribution<float> jitter(-0.28f, 0.28f);
    for (int v = 0; v < n; v++) {
        m.pos.push_back({(v % cols) + jitter(rng), (v / cols) * 1.15f + jitter(rng)});
        m.names.push_back("J" + std::to_string(v));
    }
    auto addRoad = [&](int u, int v) {
        for (const Edge& e : m.city.adj[u])
            if (e.to == v) return;
        float dx = m.pos[u].x - m.pos[v].x, dy = m.pos[u].y - m.pos[v].y;
        int w = std::max(1, (int)std::lround(std::sqrt(dx * dx + dy * dy) * 6));
        m.city.adj[u].push_back({v, w});
        m.city.adj[v].push_back({u, w});
    };
    // Candidate streets: right, down and some diagonals.
    std::vector<std::pair<int, int>> cand;
    for (int v = 0; v < n; v++) {
        int r = v / cols, c = v % cols;
        if (c + 1 < cols && v + 1 < n) cand.push_back({v, v + 1});
        if (v + cols < n) cand.push_back({v, v + cols});
        if (c + 1 < cols && v + cols + 1 < n && (r + c) % 3 == 0) cand.push_back({v, v + cols + 1});
    }
    std::shuffle(cand.begin(), cand.end(), rng);
    // Kruskal-style random spanning tree with union-find: connected city.
    std::vector<int> root(n);
    std::iota(root.begin(), root.end(), 0);
    std::function<int(int)> find = [&](int x) { return root[x] == x ? x : root[x] = find(root[x]); };
    std::vector<std::pair<int, int>> rest;
    for (auto& e : cand) {
        int a = find(e.first), b = find(e.second);
        if (a != b) {
            root[a] = b;
            addRoad(e.first, e.second);
        } else
            rest.push_back(e);
    }
    for (size_t i = 0; i < rest.size() * 45 / 100; i++) addRoad(rest[i].first, rest[i].second);

    // Hospitals on distinct junctions, 0..3 free beds (a 0 makes rerouting visible).
    std::vector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), rng);
    std::uniform_int_distribution<int> beds(0, 3);
    hospitals = std::min(hospitals, n - 1);
    for (int h = 0; h < hospitals; h++) m.city.hospitals.push_back({order[h], h == 0 ? 2 : beds(rng)});
    m.city.incident = order[hospitals];
    normalise(m.pos);
    m.title = "Random city (seed " + std::to_string(seed) + ")";
    return m;
}

std::string hospitalName(const CityMap& m, int h) {
    int node = m.city.hospitals[h].node;
    std::string n = m.names[node];
    size_t p = n.find(" (");  // "Bidholi (UPES)" -> "Bidholi"
    if (p != std::string::npos) n = n.substr(0, p);
    return n;
}
