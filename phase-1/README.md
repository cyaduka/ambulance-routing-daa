# Smart Emergency Ambulance Routing and Hospital Allocation (Phase I)

CSEG3053 DAA, PBL Project 01. Given a city road map, an incident location and
hospitals with free beds, the program finds the fastest route to the nearest
hospital that can still take the patient.

## Build and run (offline)

Needs only a C++17 compiler and `make` (on Windows, MinGW/MSYS2 g++ and `mingw32-make`).

```
make                                   # builds ambulance, run_tests, bench
./ambulance data/sample_city.txt       # array version of Dijkstra
./ambulance data/sample_city.txt heap  # heap version
make test                              # runs all test cases with both versions
make bench-run                         # timing comparison, writes results.csv
```

## Input file format

Numbers separated by spaces or new lines. Anything after `#` is a comment.

```
5 7          # junctions (numbered 0..n-1) and roads
0 1 4        # one line per road: from  to  minutes  (two-way, minutes >= 0)
...
2            # number of hospitals
3 0          # junction  free-beds
4 2
0            # junction where the incident is
```

## Output

```
HOSPITAL 4
ETA 11
ROUTE 0 2 1 3 4
```
or `NO_HOSPITAL` (none reachable with a free bed), or `ERROR: <reason>` for bad input.

## Folder layout

| File | What it does | Role |
|---|---|---|
| `src/core.cpp` | **Dijkstra (array and heap) and hospital choice** | core algorithm |
| `src/core.h` | Function contracts and the hospital-choice rule | support |
| `src/minheap.h` | Hand-written binary min-heap (no library priority queue) | support |
| `src/graph.h/.cpp` | City model and file loader with input validation | support |
| `src/dispatch.h/.cpp` | Rebuilds the route from `parent[]`, formats output | support |
| `src/main.cpp` | Command-line program | support |
| `src/bench.cpp` | Random city generator and timing/operation-count benchmark | support |
| `tests/run_tests.cpp` | Runs every case with both algorithms | support |
| `tests/cases/` | 18 case files with expected outputs (+1 missing-file case) | support |

Latest results are in `results/` (37 / 37 test checks pass). Full explanations
are in `docs/`, starting with `docs/START_HERE.md`.

## Hospital choice rule

Reachable, at least one free bed, smallest ETA. If ETAs tie, more free beds
wins; if those tie too, the smaller junction number wins.

## Test cases

| # | Type | What it checks | Expected |
|---|---|---|---|
| 01 | Normal | Nearest hospital (D) is full, so go to E | E, 11 min, 0-2-1-3-4 |
| 02 | Normal | Nearest hospital has a bed | D, 8 min, 0-2-1-3 |
| 03 | Boundary | City with one junction, hospital at the incident | 0 min |
| 04 | Boundary | Hospital exists but no road reaches it | NO_HOSPITAL |
| 05 | Boundary | Every hospital full | NO_HOSPITAL |
| 06 | Boundary | No hospitals at all | NO_HOSPITAL |
| 07 | Boundary | Road that takes 0 minutes | 0 min |
| 08 | Boundary | Equal ETA, more beds wins | junction 2 |
| 09 | Boundary | Equal ETA and beds, smaller junction wins | junction 1 |
| 10 | Adversarial | Direct road (10) slower than a 3-road detour (3) | 3 min via 0-1-2-3 |
| 11 | Adversarial | Two parallel roads and a self-loop | 3 min |
| 12-18 | Invalid | Negative minutes, bad junction, text, file too short, bad incident, 0 junctions, extra data | ERROR |
| 19 | Invalid | File does not exist | ERROR |

## Complexity (to explain in the viva)

| Version | Time | Extra space | Best for |
|---|---|---|---|
| Array scan | O(V^2) | O(V) | Dense maps (E close to V^2) |
| Binary heap | O((V + E) log V) | O(V + E) | Sparse maps (real road networks) |

Dijkstra is a **greedy** algorithm. It is correct only when no road has a
negative time, which is why the loader rejects negative minutes.
Stress testing: `bench` runs cities up to 16,000 junctions.
