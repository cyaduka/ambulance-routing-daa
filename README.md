# 🚑 Smart Emergency Ambulance Routing & Hospital Allocation

A C++17 emergency dispatcher that finds the **fastest route from an incident to the nearest hospital that still has a free bed**, allocates **many patients at once** when beds are scarce, and **measures four shortest-path algorithms** against each other. It ships with a native **Windows GUI** where the map is drawn live and the ambulance drives the chosen route.

> PBL Project 01 · **CSEG3053 Design and Analysis of Algorithms** · UPES Dehradun
> **Author:** Chirag Yaduka · Batch 21 · Faculty: Sandeep Kumain

![Live dispatch: the ambulance driving the fastest route](gui/screenshots/02_dispatch_drive.png)

---

## ✨ Highlights

- **Dijkstra with a hand-written binary min-heap** (no STL priority queue), plus an O(V²) array version for comparison.
- **Dynamic-programming baselines:** Bellman-Ford and Floyd-Warshall, raced against Dijkstra on the same graphs.
- **Many-patient allocation:** greedy vs **maximum bipartite matching** (augmenting paths) with a golden-hour limit.
- **96 automated tests** (Phase II), including a brute-force oracle and a 100,000-junction stress test.
- **Zero-dependency Windows GUI** (Win32 + GDI+), with a prebuilt `.exe` in [`release/AmbulanceGUI.zip`](release/AmbulanceGUI.zip).

## 🧠 Algorithms

| Algorithm | Paradigm | Time | Space | Used for |
|---|---|---|---|---|
| Dijkstra (array) | Greedy | O(V²) | O(V) | Baseline, dense graphs |
| **Dijkstra (min-heap)** | Greedy | **O((V+E) log V)** | O(V+E) | Main router |
| Bellman-Ford | Dynamic programming | O(V·E) | O(V) | Comparison |
| Floyd-Warshall | Dynamic programming | Θ(V³) | Θ(V²) | All-pairs, many queries |
| Greedy allocation | Greedy | O(I·H) | O(H) | Many patients (fast) |
| Maximum matching | Augmenting paths | O(I²·H) | O(I·H) | Many patients (optimal count) |

V = junctions, E = roads, I = incidents, H = hospitals.

**How one dispatch works:** run Dijkstra once from the incident → among hospitals with `beds > 0`, pick the smallest travel time (ties: more free beds, then smaller junction id) → rebuild the route from `parent[]`.

## 📊 Headline results

- Heap Dijkstra is **~167× faster** than array Dijkstra at 16,000 junctions.
- Floyd-Warshall only pays off after **~3,700 queries** on a fixed 500-junction map.
- Matching serves up to **~10% more patients** than greedy when beds are scarce (**8 of 8 vs 5 of 8** in the rush-hour scenario).

<p align="center">
  <img src="phase-2/results/charts/fig1_sparse_runtime.png" width="49%">
  <img src="phase-2/results/charts/fig4_allocation.png" width="49%">
</p>

## 🖥️ GUI

| Live Dispatch | Many Patients | Algorithm Race |
|---|---|---|
| ![](gui/screenshots/04_capacity_shock.png) | ![](gui/screenshots/06_allocation.png) | ![](gui/screenshots/07_race.png) |

- **Live Dispatch:** Dehradun map; click to place an emergency, watch Dijkstra settle junctions, then the ambulance drives the route. Change bed counts and the route changes.
- **Many Patients:** greedy vs maximum matching side by side, with a golden-hour slider.
- **Algorithm Race:** all four algorithms on the same random city (100 to 3,000 junctions), timed live, answers cross-checked, log-scale chart.
- **How It Works:** the pipeline from input file to route.

Keys: `1`–`4` switch tabs, `Space` dispatches, `R` makes a new random city.

## 🚀 Getting started

**Just run it (Windows):** download [`release/AmbulanceGUI.zip`](release/AmbulanceGUI.zip), unzip, double-click `AmbulanceGUI.exe` (keep the `data` folder next to it).

**Build the console version (any OS, needs a C++17 compiler and make):**

```bash
cd phase-2
make                                               # builds ambulance, run_tests, bench
./ambulance                                        # menu-driven app
./ambulance data/scenarios/dehradun_city.txt heap  # one-shot answer
make test                                          # 96 automated checks
make bench-run                                     # experiments -> results/*.csv
```

**Build the GUI (Windows, MinGW-w64 g++):**

```bat
cd gui
build.bat        :: or: mingw32-make
```

## 📁 Repository layout

| Folder | What it is |
|---|---|
| [`phase-1/`](phase-1) | Phase I: core router (Dijkstra + min-heap, hospital choice), 18 test cases, 37 checks |
| [`phase-2/`](phase-2) | Phase II: DP algorithms, many-patient allocation, benchmarks, 96 checks, charts, docs |
| [`gui/`](gui) | Windows GUI; `src/core` is the Phase II algorithm code unchanged, `src/gui` is the interface |
| [`docs/`](docs) | Project report, presentation and poster (PDF) |
| [`release/`](release) | Prebuilt Windows GUI (`AmbulanceGUI.exe` + data, zipped) |

Each folder has its own README, and `phase-*/docs/` contains the design, code walkthrough, testing results and limitations.

## 📄 Input format

```
# comments start with #
<junctions> <roads>
<u> <v> <minutes>        # one line per two-way road
<hospitals>
<junction> <free beds>   # one line per hospital
<incident junction>
```

Every file is validated (negative times, out-of-range junctions, non-numbers, missing or extra data) with a clear error message.

## 👤 Author

**Chirag Yaduka** · B.Tech CSE, UPES Dehradun
Course: CSEG3053 Design and Analysis of Algorithms · Faculty: Sandeep Kumain
