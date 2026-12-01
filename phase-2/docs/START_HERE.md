# Start here (Phase II)

**PBL Project 01: Smart Emergency Ambulance Routing and Hospital Allocation**, final
version. Phase I is in the separate `Phase_I` folder, kept unchanged, as the rules ask.

## What the product does

An offline, menu-driven C++17 program for an emergency dispatcher:

1. **Dispatch one patient:** finds the fastest route to the nearest hospital that
   still has a free bed, and can admit the patient (one bed is used).
2. **Allocate many patients at once:** when several emergencies happen together
   and beds are scarce, it serves as many patients as possible within a time
   limit. It compares a simple greedy plan with an optimal **maximum bipartite
   matching** plan.
3. **Compare algorithms:** runs four shortest-path algorithms on the same city,
   checks they agree, and shows time and operation counts.
4. **Experiment:** generates random cities, runs benchmarks and exports CSV.

## Algorithms and paradigms

| Algorithm | Paradigm | Used for | Time |
|---|---|---|---|
| Dijkstra, array scan | Greedy | Shortest routes | O(V²) |
| Dijkstra, binary heap | Greedy | Shortest routes (**default**) | O((V+E) log V) |
| Bellman-Ford | Dynamic programming | Comparison baseline | O(V·E) |
| Floyd-Warshall | Dynamic programming | All-pairs, many queries | O(V³) |
| Greedy allocation | Greedy | Many patients, fast plan | O(I·H) |
| Max bipartite matching (augmenting paths) | Graph matching / flow | Many patients, optimal count | O(I²·H) |

## Read in this order

| # | File | Why |
|---|---|---|
| 1 | `01_Changes_Since_Phase_I.md` | What improved (4 marks for this) |
| 2 | `02_Design.md` | Problem, pseudocode, correctness, complexity of every algorithm |
| 3 | `03_Code_Walkthrough.md` | Every file explained |
| 4 | `04_Testing_and_Results.md` | 96 tests, benchmarks, charts and what they mean |
| 5 | `05_Limitations_and_Reflection.md` | Error analysis and limits (5 marks) |
| 6 | `06_User_Guide.md` | How to use every menu option, with screenshots |
| 7 | `07_Viva_Prep.md` | Questions with answers, live-change practice |

## Build and run

Linux / Mac:
```
make
./ambulance                                    # the menu
./ambulance data/scenarios/dehradun_city.txt heap   # one-shot answer
make test                                      # 96 automated checks
make bench-run                                 # experiments, CSV into results/
```

Windows (MinGW or MSYS2):
```
mingw32-make
ambulance.exe
run_tests.exe tests\cases
mkdir results & bench.exe results
```

Without make:
```
g++ -std=c++17 -O2 -o ambulance src/main.cpp src/graph.cpp src/core.cpp src/dp.cpp src/dispatch.cpp src/allocation.cpp src/benchmark.cpp
g++ -std=c++17 -O2 -o run_tests tests/run_tests.cpp src/graph.cpp src/core.cpp src/dp.cpp src/dispatch.cpp src/allocation.cpp src/benchmark.cpp
g++ -std=c++17 -O2 -o bench src/bench.cpp src/graph.cpp src/core.cpp src/dp.cpp src/dispatch.cpp src/allocation.cpp src/benchmark.cpp
```

## 10-minute demo script for the evaluation

1. `make test` → **96 / 96 passed**.
2. `./ambulance`, option 1, load `data/scenarios/dehradun_city.txt`, option 2 to show beds.
3. Option 3, incident `0`, algorithm `2` → Survey Chowk (junction 5), 4 min. Admit `y`.
4. Option 1, load `data/scenarios/capacity_shock.txt`, option 3, incident 0 → Survey
   Chowk is full, so it **reroutes** to Jogiwala (junction 7), 12 min.
5. Option 1, reload `dehradun_city.txt`, option 4, file
   `data/scenarios/incidents_rush_hour.txt`, limit `15` → greedy serves **5 of 8**,
   matching serves **8 of 8**.
6. Option 1, load `data/scenarios/stress_50000.txt`, option 5 → array Dijkstra about
   8 seconds, heap Dijkstra about 18 ms, same answers.
7. Show `results/charts/` and give the one-line conclusion for each chart.

## Before the evaluation

- Copy this folder to a dated name, for example `Phase_II_2026-11-24`, and the
  Phase I folder stays as it is.
- Practise the live changes in `07_Viva_Prep.md` at least once each.
