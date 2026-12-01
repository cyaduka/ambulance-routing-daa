// app.h - the state of the GUI and the functions that call the Phase II
// algorithms. Drawing lives in draw.cpp, the Windows window in main_win.cpp.
//
//   +-------------+      +------------------+      +---------------------+
//   | main_win.cpp| ---> | app.cpp (logic)  | ---> | src/core/*.cpp      |
//   | window,loop |      | dispatch, alloc, |      | Dijkstra, heap, BF, |
//   | mouse, keys |      | race, scaling    |      | Floyd, matching     |
//   +-------------+      +------------------+      +---------------------+
//          |                      ^
//          v                      |
//   +-----------------------------+
//   | draw.cpp: map, panels, charts (reads the state, buttons change it)
//   +-----------------------------+
#ifndef APP_H
#define APP_H

#include <array>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>

#include "allocation.h"
#include "citymap.h"

// The four shortest-path algorithms, in the order shown on screen.
const int ALGO_COUNT = 4;
extern const char* ALGO_KEY[ALGO_COUNT];          // "array", "heap", "bellman", "floyd"
extern const wchar_t* ALGO_NAME[ALGO_COUNT];      // "Dijkstra (array)" ...
extern const wchar_t* ALGO_BIG_O[ALGO_COUNT];     // "O(V²)" ...
extern const wchar_t* ALGO_PARADIGM[ALGO_COUNT];  // "Greedy" / "Dynamic programming"

enum Tab { TAB_DISPATCH, TAB_ALLOC, TAB_RACE, TAB_HOW, TAB_COUNT };

// Dispatch animation: search -> choose hospital -> drive -> arrived.
enum Phase { IDLE, SEARCH, CHOOSE, DRIVE, ARRIVED, NO_HOSPITAL };

struct DispatchState {
    int algo = 1;  // Dijkstra (heap)
    Phase phase = IDLE;
    float t = 0;   // seconds since the phase started
    int source = -1;
    std::vector<long long> dist;  // from computeRoutes()
    std::vector<int> parent;
    std::vector<int> order;       // reachable junctions sorted by distance
    int chosen = -1;              // index into city.hospitals, from chooseHospital()
    std::vector<int> route;       // from buildRoute()
    std::vector<long long> cum;   // minutes from the incident to route[i]
    long long eta = 0;
    double micros = 0;            // average running time of the algorithm
    long long ops = 0;            // g_opCount for one run
    float stepDur = 0.2f, driveDur = 3;
    bool reserveBed = true;       // an arriving ambulance takes one bed
    bool bedTaken = false;
    bool showTable = false;
    int deliveries = 0;
};

struct AllocState {
    std::vector<int> incidents;   // junction of each patient, arrival order
    long long limit = 15;         // golden-hour limit in minutes
    AllocationResult greedy, matching;
    bool has = false;
    double greedyUs = 0, matchUs = 0, etaUs = 0;
    int view = 2;                 // 0 greedy, 1 matching, 2 side by side
    float t = 0;
};

struct RaceLane {
    double ms = 0;
    long long ops = 0;
    bool skipped = false;
};

struct RaceState {
    int V = 1500;
    int dense = 0;                // 0: E = 4V, 1: E = V(V-1)/8
    std::atomic<bool> running{false};
    std::atomic<bool> fresh{false};  // a result just arrived: start the animation
    RaceLane lane[ALGO_COUNT];
    long long E = 0;
    int runV = 0;
    bool agree = false, has = false;
    float t = 0;

    std::atomic<bool> scaling{false};
    std::atomic<int> scaleDone{0};
    int scaleTotal = 0;
    std::mutex mu;                               // guards the two vectors below
    std::vector<int> sizes;
    std::vector<std::array<double, ALGO_COUNT>> scaleMs;  // -1 = skipped
    float scaleT = 0;
};

struct App {
    CityMap map;
    std::vector<int> originalBeds;  // to undo bed edits
    int tab = TAB_DISPATCH;
    int hover = -1;                 // junction under the mouse
    float time = 0;                 // seconds since start, drives pulses
    std::wstring toast;
    float toastT = 0;
    bool toastBad = false;
    bool wantHand = false;          // mouse is over something clickable
    unsigned randomSeed = 7;
    int scenario = 0;               // 0 Dehradun, 1 capacity shock, 2 random, 3 file

    DispatchState d;
    AllocState a;
    RaceState r;
};

// ---- logic (app.cpp) ----
void showToast(App& app, const std::wstring& msg, bool bad = false);
bool loadScenario(App& app, const std::string& path, int scenarioId);
void useCity(App& app, const CityMap& m, int scenarioId);
void newRandomCity(App& app);
void resetDispatch(App& app);
void setIncident(App& app, int junction);
void startDispatch(App& app);
void skipPhase(App& app);
void update(App& app, float dt);

void loadRushHour(App& app);
void randomPatients(App& app, int k);
void runAllocation(App& app);

void startRace(App& app);
void startScaling(App& app);

// Floyd-Warshall above this size is skipped in the race (V^3 steps).
const int RACE_FLOYD_MAX = 700;

// ---- implemented in main_win.cpp (Windows file dialog) ----
bool openFileDialog(std::string& path);

// ---- small helpers shared by the drawing code ----
std::wstring W(const std::string& s);
std::wstring fmtInt(long long v);         // 12,345
std::wstring fmtMs(double ms);            // 0.42 ms / 12.3 ms / 1.21 s
std::wstring routeText(const App& app);   // ISBT -> Clock Tower -> ...

#endif
