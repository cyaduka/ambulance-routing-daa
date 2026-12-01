// app.cpp - GUI logic. Every algorithm the GUI shows is the unchanged Phase II
// code in src/core: computeRoutes(), chooseHospital(), buildRoute(),
// buildEtaTable(), greedyAllocate(), matchingAllocate(), randomCity().
// This file only decides WHEN to call them and stores the answers for drawing.
#include "app.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <thread>

#include "benchmark.h"
#include "core.h"
#include "dispatch.h"
#include "dp.h"

const char* ALGO_KEY[ALGO_COUNT] = {"array", "heap", "bellman", "floyd"};
const wchar_t* ALGO_NAME[ALGO_COUNT] = {L"Dijkstra (array)", L"Dijkstra (heap)", L"Bellman-Ford",
                                        L"Floyd-Warshall"};
const wchar_t* ALGO_BIG_O[ALGO_COUNT] = {L"O(V²)", L"O((V+E) log V)", L"O(V·E)", L"Θ(V³)"};
const wchar_t* ALGO_PARADIGM[ALGO_COUNT] = {L"Greedy", L"Greedy + min-heap", L"Dynamic programming",
                                            L"Dynamic programming"};

namespace {

using Clock = std::chrono::steady_clock;

double usSince(Clock::time_point t0) {
    return std::chrono::duration<double, std::micro>(Clock::now() - t0).count();
}

float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

}  // namespace

// ------------------------------------------------------------------ helpers

std::wstring W(const std::string& s) { return std::wstring(s.begin(), s.end()); }

std::wstring fmtInt(long long v) {
    std::wstring s = std::to_wstring(v < 0 ? -v : v), out;
    for (size_t i = 0; i < s.size(); i++) {
        if (i && (s.size() - i) % 3 == 0) out += L',';
        out += s[i];
    }
    return (v < 0 ? L"-" : L"") + out;
}

std::wstring fmtMs(double ms) {
    wchar_t b[32];
    if (ms < 0.01) swprintf(b, 32, L"%.1f µs", ms * 1000);
    else if (ms < 1) swprintf(b, 32, L"%.3f ms", ms);
    else if (ms < 100) swprintf(b, 32, L"%.2f ms", ms);
    else if (ms < 1000) swprintf(b, 32, L"%.0f ms", ms);
    else swprintf(b, 32, L"%.2f s", ms / 1000);
    return b;
}

std::wstring routeText(const App& app) {
    std::wstring s;
    for (size_t i = 0; i < app.d.route.size(); i++) {
        if (i) s += L"  →  ";
        s += W(app.map.names[app.d.route[i]]);
    }
    return s;
}

void showToast(App& app, const std::wstring& msg, bool bad) {
    app.toast = msg;
    app.toastT = 3.5f;
    app.toastBad = bad;
}

// ------------------------------------------------------------------ city

void useCity(App& app, const CityMap& m, int scenarioId) {
    app.map = m;
    app.scenario = scenarioId;
    app.originalBeds.clear();
    for (const Hospital& h : m.city.hospitals) app.originalBeds.push_back(h.freeBeds);
    app.hover = -1;
    app.d.deliveries = 0;
    resetDispatch(app);
    // Patients for the allocation tab: the rush-hour file for Dehradun, random otherwise.
    if (scenarioId <= 1) loadRushHour(app);
    else randomPatients(app, std::min(10, std::max(1, m.city.n / 3)));
}

bool loadScenario(App& app, const std::string& path, int scenarioId) {
    CityMap m;
    std::string err;
    if (!loadCityMap(path, m, err)) {
        // Same validation messages as the console app (graph.cpp).
        showToast(app, L"Could not load " + W(path) + L": " + W(err), true);
        return false;
    }
    if (scenarioId == 0) m.title = "Dehradun (sample city)";
    if (scenarioId == 1) m.title = "Dehradun - capacity shock";
    useCity(app, m, scenarioId);
    showToast(app, L"Loaded " + W(app.map.title) + L"  ·  " + std::to_wstring(m.city.n) + L" junctions, " +
                       std::to_wstring(m.city.hospitals.size()) + L" hospitals");
    return true;
}

void newRandomCity(App& app) {
    app.randomSeed = app.randomSeed * 1103515245u + 12345u;
    useCity(app, randomGridCity(42, 6, app.randomSeed % 100000), 2);
    showToast(app, L"Generated a random city with 42 junctions and 6 hospitals");
}

// ------------------------------------------------------------------ dispatch

void resetDispatch(App& app) {
    DispatchState& d = app.d;
    d.phase = IDLE;
    d.t = 0;
    d.dist.clear();
    d.parent.clear();
    d.order.clear();
    d.route.clear();
    d.cum.clear();
    d.chosen = -1;
    d.bedTaken = false;
}

void setIncident(App& app, int junction) {
    if (junction < 0 || junction >= app.map.city.n) return;
    app.map.city.incident = junction;
    resetDispatch(app);
}

void startDispatch(App& app) {
    DispatchState& d = app.d;
    const City& city = app.map.city;
    resetDispatch(app);
    d.source = city.incident;
    const std::string algo = ALGO_KEY[d.algo];

    // 1) Shortest paths from the incident with the chosen algorithm (dispatch.cpp).
    std::string err;
    g_opCount = 0;
    if (!computeRoutes(city, d.source, algo, d.dist, d.parent, err)) {
        showToast(app, W(err), true);
        return;
    }
    d.ops = g_opCount;

    // Average running time: repeat for ~15 ms so tiny cities still give a stable number.
    std::vector<long long> dist2;
    std::vector<int> parent2;
    int reps = 0;
    auto t0 = Clock::now();
    do {
        computeRoutes(city, d.source, algo, dist2, parent2, err);
        reps++;
    } while (usSince(t0) < 15000 && reps < 20000);
    d.micros = usSince(t0) / reps;

    // 2) Hospital choice (core.cpp) and the route (dispatch.cpp).
    d.chosen = chooseHospital(city, d.dist);
    if (d.chosen >= 0) {
        int node = city.hospitals[d.chosen].node;
        d.route = buildRoute(d.parent, node);
        d.eta = d.dist[node];
        for (int v : d.route) d.cum.push_back(d.dist[v]);
    }

    // Order for the animation: Dijkstra settles junctions in increasing distance.
    for (int v = 0; v < city.n; v++)
        if (d.dist[v] < INF) d.order.push_back(v);
    std::stable_sort(d.order.begin(), d.order.end(), [&](int a, int b) { return d.dist[a] < d.dist[b]; });

    d.stepDur = clampf(2.4f / std::max<size_t>(1, d.order.size()), 0.05f, 0.2f);
    d.driveDur = clampf(d.eta * 0.22f, 2.2f, 6.0f);
    d.phase = SEARCH;
    d.t = 0;
}

static float searchLength(const DispatchState& d) { return d.stepDur * (d.order.size() + 2); }

void skipPhase(App& app) {
    DispatchState& d = app.d;
    if (d.phase == SEARCH) d.t = searchLength(d);
    else if (d.phase == CHOOSE) d.t = 1.4f;
    else if (d.phase == DRIVE) d.t = d.driveDur;
}

static void updateDispatch(App& app, float dt) {
    DispatchState& d = app.d;
    d.t += dt;
    switch (d.phase) {
        case SEARCH:
            if (d.t >= searchLength(d)) d.phase = CHOOSE, d.t = 0;
            break;
        case CHOOSE:
            if (d.t >= 1.4f) {
                d.phase = d.chosen >= 0 ? DRIVE : NO_HOSPITAL;
                d.t = 0;
            }
            break;
        case DRIVE:
            if (d.t >= d.driveDur) {
                d.phase = ARRIVED;
                d.t = 0;
                d.deliveries++;
                if (d.reserveBed && !d.bedTaken && d.chosen >= 0) {
                    // The patient now occupies a bed: the next dispatch sees one bed fewer.
                    app.map.city.hospitals[d.chosen].freeBeds--;
                    d.bedTaken = true;
                }
            }
            break;
        default:
            break;
    }
}

// ------------------------------------------------------------------ allocation

void loadRushHour(App& app) {
    std::vector<int> inc;
    std::string err;
    if (app.map.city.n == 15 && loadIncidents("data/scenarios/incidents_rush_hour.txt", 15, inc, err)) {
        app.a.incidents = inc;
        app.a.limit = 15;
    } else {
        randomPatients(app, 8);
        return;
    }
    runAllocation(app);
}

void randomPatients(App& app, int k) {
    static std::mt19937 rng(2026);
    app.a.incidents.clear();
    std::uniform_int_distribution<int> node(0, app.map.city.n - 1);
    for (int i = 0; i < k; i++) app.a.incidents.push_back(node(rng));
    runAllocation(app);
}

void runAllocation(App& app) {
    AllocState& a = app.a;
    a.t = 0;
    a.has = false;
    if (a.incidents.empty()) return;
    // Beds as loaded from the file: allocation plans a fresh shift.
    City c = app.map.city;
    for (size_t h = 0; h < c.hospitals.size(); h++) c.hospitals[h].freeBeds = app.originalBeds[h];

    auto t0 = Clock::now();
    std::vector<std::vector<long long>> eta = buildEtaTable(c, a.incidents);
    a.etaUs = usSince(t0);
    t0 = Clock::now();
    a.greedy = greedyAllocate(c, a.incidents, eta, a.limit);
    a.greedyUs = usSince(t0);
    t0 = Clock::now();
    a.matching = matchingAllocate(c, a.incidents, eta, a.limit);
    a.matchUs = usSince(t0);
    a.has = true;
}

// ------------------------------------------------------------------ race

namespace {

// One run of algorithm `k` from junction 0; returns ms and fills ops / dist.
double timeOnce(int k, const City& c, long long& ops, std::vector<long long>& dist) {
    std::vector<int> parent;
    std::string err;
    g_opCount = 0;
    auto t0 = Clock::now();
    computeRoutes(c, 0, ALGO_KEY[k], dist, parent, err);
    double ms = usSince(t0) / 1000.0;
    ops = g_opCount;
    return ms;
}

// Repeats until at least ~30 ms were spent (or 1 run if it is slow).
double timeAvg(int k, const City& c, long long& ops, std::vector<long long>& dist) {
    double total = 0;
    int reps = 0;
    do {
        total += timeOnce(k, c, ops, dist);
        reps++;
    } while (total < 30 && reps < 200);
    return total / reps;
}

long long edgesFor(int V, int dense) { return dense ? (long long)V * (V - 1) / 8 : 4LL * V; }

}  // namespace

void startRace(App& app) {
    RaceState& r = app.r;
    if (r.running || r.scaling) return;
    r.running = true;
    int V = r.V, dense = r.dense;
    std::thread([&r, V, dense]() {
        std::mt19937 rng(42);
        City c = randomCity(V, edgesFor(V, dense), 0, rng);  // benchmark.cpp
        std::vector<long long> ref, dist;
        bool agree = true;
        RaceLane lanes[ALGO_COUNT];
        for (int k = 0; k < ALGO_COUNT; k++) {
            if (k == 3 && V > RACE_FLOYD_MAX) {
                lanes[k].skipped = true;
                continue;
            }
            lanes[k].ms = timeAvg(k, c, lanes[k].ops, dist);
            if (ref.empty()) ref = dist;
            else if (dist != ref) agree = false;  // all algorithms must give identical distances
        }
        for (int k = 0; k < ALGO_COUNT; k++) r.lane[k] = lanes[k];
        r.E = edgesFor(V, dense);
        r.runV = V;
        r.agree = agree;
        r.has = true;
        r.fresh = true;
        r.running = false;
    }).detach();
}

void startScaling(App& app) {
    RaceState& r = app.r;
    if (r.running || r.scaling) return;
    std::vector<int> sizes = {100, 200, 400, 800, 1600, 3200};
    {
        std::lock_guard<std::mutex> lock(r.mu);
        r.sizes.clear();
        r.scaleMs.clear();
    }
    r.scaleTotal = (int)sizes.size();
    r.scaleDone = 0;
    r.scaleT = 0;
    r.scaling = true;
    int dense = r.dense;
    std::thread([&r, sizes, dense]() {
        std::mt19937 rng(7);
        for (int V : sizes) {
            City c = randomCity(V, edgesFor(V, dense), 0, rng);
            std::array<double, ALGO_COUNT> row;
            std::vector<long long> dist;
            long long ops;
            for (int k = 0; k < ALGO_COUNT; k++) {
                bool skip = (k == 3 && V > 800) || (dense && k == 2 && V > 1600);
                row[k] = skip ? -1 : timeAvg(k, c, ops, dist);
            }
            {
                std::lock_guard<std::mutex> lock(r.mu);
                r.sizes.push_back(V);
                r.scaleMs.push_back(row);
            }
            r.scaleDone++;
        }
        r.scaling = false;
    }).detach();
}

// ------------------------------------------------------------------ frame update

void update(App& app, float dt) {
    app.time += dt;
    if (app.toastT > 0) app.toastT -= dt;
    updateDispatch(app, dt);
    app.a.t += dt;
    if (app.r.fresh) {
        app.r.fresh = false;
        app.r.t = 0;
    }
    app.r.t += dt;
    app.r.scaleT += dt;
}
