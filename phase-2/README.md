# Smart Emergency Ambulance Routing and Hospital Allocation (Phase II)

CSEG3053 DAA, PBL Project 01. An offline C++17 dispatcher: fastest route to the
nearest hospital with a free bed, optimal allocation of many patients when beds
are scarce, and a measured comparison of four shortest-path algorithms.

**Start with `docs/START_HERE.md`.**

## Build, run, test (offline)

Needs only a C++17 compiler and `make` (Windows: MinGW/MSYS2 and `mingw32-make`).

```
make                     # builds ambulance, run_tests, bench
./ambulance              # menu-driven product
./ambulance data/scenarios/dehradun_city.txt heap   # one-shot answer
make test                # 96 automated checks
make bench-run           # 4 experiments, CSV files into results/
```

## Folder layout

| Path | Contents |
|---|---|
| `src/core.cpp` | Dijkstra (array, heap), hospital choice |
| `src/minheap.h` | Hand-written binary min-heap |
| `src/dp.cpp` | Bellman-Ford, Floyd-Warshall |
| `src/allocation.cpp` | Many patients: greedy vs maximum bipartite matching |
| `src/graph.cpp` | City and incident file loaders with validation |
| `src/dispatch.cpp` | Algorithm selection, route rebuilding, output |
| `src/benchmark.cpp` | Random city generator and experiments |
| `src/main.cpp` | Menu app |
| `src/bench.cpp` | Experiments from the command line |
| `tests/` | Test runner, 18 city cases, 6 incident-file cases |
| `data/scenarios/` | Sample city, capacity shock, rush hour, 50,000-junction stress city |
| `results/` | Test output, benchmark CSVs and output, `charts/` |
| `screenshots/` | Six screenshots of the working app |
| `demo_transcripts/` | The exact text of those sessions |
| `docs/` | Design, walkthrough, results, limitations, user guide, viva prep, declaration |

## Algorithms

| Algorithm | Paradigm | Time | Space |
|---|---|---|---|
| Dijkstra (array) | Greedy | O(V²) | O(V) |
| Dijkstra (heap) | Greedy | O((V+E) log V) | O(V+E) |
| Bellman-Ford | Dynamic programming | O(V·E) | O(V) |
| Floyd-Warshall | Dynamic programming | Θ(V³) | Θ(V²) |
| Greedy allocation | Greedy | O(I·H) | O(H) |
| Maximum matching | Augmenting paths | O(I²·H) | O(I·H) |

## Headline results

- 96 / 96 tests pass, including a brute-force oracle and a 100,000-junction stress test.
- Heap Dijkstra is ~167× faster than array Dijkstra at 16,000 junctions.
- Floyd-Warshall pays off only after ~3,700 queries on a fixed 500-junction map.
- Matching serves up to ~10% more patients than greedy when beds are scarce
  (8 of 8 vs 5 of 8 in the rush-hour scenario).
