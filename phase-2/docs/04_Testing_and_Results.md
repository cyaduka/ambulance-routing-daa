# Testing and results

Raw evidence: `results/test_results.txt`, `results/benchmark_output.txt`, the CSV
files in `results/`, charts in `results/charts/`, screenshots in `screenshots/`.
Machine: Intel Xeon 2.8 GHz, 4 cores, g++ 13.3, `-O2`. Times on your laptop will
differ; the shapes of the curves will not.

## 1. Automated tests: 96 / 96 pass

Run with `make test` (takes under a second).

### Part A: case files × 4 algorithms (73 checks)

Every Phase I case now runs with array Dijkstra, heap Dijkstra, Bellman-Ford and
Floyd-Warshall, and all four must print exactly the expected output.

| # | Type | What it checks | Expected | Actual |
|---|---|---|---|---|
| 01 | Normal | Nearest hospital (D) full, go to E | E, 11 min, 0-2-1-3-4 | Same ✅ (×4) |
| 02 | Normal | Nearest hospital has a bed | D, 8 min, 0-2-1-3 | Same ✅ (×4) |
| 03 | Boundary | One junction, hospital on it | 0 min | Same ✅ (×4) |
| 04 | Boundary | Hospital unreachable | NO_HOSPITAL | Same ✅ (×4) |
| 05 | Boundary | All hospitals full | NO_HOSPITAL | Same ✅ (×4) |
| 06 | Boundary | No hospitals | NO_HOSPITAL | Same ✅ (×4) |
| 07 | Boundary | 0-minute road | 0 min | Same ✅ (×4) |
| 08 | Boundary | Equal ETA, more beds wins | junction 2 | Same ✅ (×4) |
| 09 | Boundary | Equal ETA and beds, smaller junction wins | junction 1 | Same ✅ (×4) |
| 10 | Adversarial | Direct road slower than detour | 3 min via 0-1-2-3 | Same ✅ (×4) |
| 11 | Adversarial | Parallel roads + self-loop | 3 min | Same ✅ (×4) |
| 12-18 | Invalid | Negative time, bad junction, text, short file, bad incident, 0 junctions, extra data | ERROR with reason | Same ✅ (×4) |
| 19 | Invalid | Missing file | ERROR: cannot open file | Same ✅ |

### Part B: incident files (6 checks)

| File | Expected | Actual |
|---|---|---|
| `01_valid` (3 patients) | OK 4 0 9 | Same ✅ |
| `02` count says 3, only 2 given | ERROR: expected 3 ..., found 2 | Same ✅ |
| `03` junction 10 in a 10-junction city | ERROR: incident 2 ... does not exist | Same ✅ |
| `04` empty file | ERROR: incident file is empty | Same ✅ |
| `05` zero patients | ERROR: must be at least 1 | Same ✅ |
| `06` letter instead of number | ERROR: line 2: not a number: x | Same ✅ |

### Part C: allocation cases (9 checks)

| Case | Setup | Expected | Actual |
|---|---|---|---|
| C1 greedy trap | A near H1 (5) and H2 (10); B only reaches H1 in time; limit 15 | Greedy serves 1, matching serves 2 (A→H2, B→H1), total 15 min | Same ✅ ✅ ✅ |
| C2 capacity | 3 patients, 1 hospital with 2 beds | Both serve exactly 2 | Same ✅ ✅ |
| C3 unreachable | One patient has no road to any hospital | That patient not served | Same ✅ |
| C4 limit 0 | Only the patient already at the hospital | 1 served | Same ✅ |
| C5 no hospitals | - | 0 served | Same ✅ |
| C6 full hospital | Closest hospital has 0 beds | Sent to the next one (9 min) | Same ✅ |

### Part D: random cross-check (2 checks covering 300 cities)

300 random cities with 1 to 40 junctions, possibly **disconnected**, with
**0-minute roads**, **parallel roads** and **self-loops**:
- D1: heap Dijkstra, Bellman-Ford and Floyd-Warshall give the same `dist[]` as
  array Dijkstra on every city ✅
- D2: every route from every algorithm is re-walked road by road; it starts at
  the incident, ends at the target, uses only real roads, and its length equals
  the reported ETA ✅

### Part E: brute-force oracle (3 checks covering 500 cases)

500 random allocations (1-7 patients, 1-4 hospitals, 0-2 beds, some
unreachable). A brute-force search tries every possible plan.
- E1: matching always serves **exactly the maximum** ✅
- E2: every greedy and matching plan respects beds and the time limit ✅
- E3: greedy never exceeds the maximum ✅
- Greedy served fewer than the maximum in **19 of 500** cases (3.8%).

### Part F: stress (3 checks)

- 100,000 junctions, 400,000 roads: every junction reached ✅
- Heap Dijkstra time: **75 ms** (limit 2 s) ✅
- A hospital is chosen on the large city ✅

## 2. Scenario demonstrations

| Scenario | File | Result |
|---|---|---|
| Normal operation | `dehradun_city.txt`, incident 0 | Survey Chowk (junction 5), 4 min, route 0→5 |
| Capacity shock | `capacity_shock.txt`, incident 0 | Survey Chowk full → Jogiwala (junction 7), 12 min, route 0→6→7 |
| Rush hour | `dehradun_city.txt` + `incidents_rush_hour.txt`, limit 15 | Greedy 5 of 8 served, matching 8 of 8 |
| Large-data stress | `stress_50000.txt` (50,000 junctions, 100,000 roads) | Array Dijkstra 8,225 ms, heap 17.8 ms, Bellman-Ford 11.4 ms, all agree on ETA 49 |

Screenshots: `screenshots/02_dispatch.png`, `03_capacity_shock.png`,
`04_allocation.png`, `05_compare_stress.png`.

**Why the rush hour differs:** patient 1 is at junction 5, which *is* a
hospital, so greedy gives them a bed there (0 min). Patients 3, 4 and 5 then take
the other three beds at junction 5, and patient 2 takes the only bed at Clement
Town (junction 11). Patients 6 and 8 (at junction 1) can only reach junctions 5
and 11 within 15 minutes, and patient 7 is *at* junction 11, so all three are
stranded. Matching instead sends patient 1 to Jogiwala (10 min), patients 3 and
4 to Mussoorie Diversion (9 min), and patient 2 to Survey Chowk, which keeps
Clement Town's bed for patient 7. Total ETA is higher (68 vs 21 min) because 3
more people get treated.

## 3. Experiment 1: four algorithms, growing cities

`results/charts/fig1_sparse_runtime.png`

![Sparse runtime](../results/charts/fig1_sparse_runtime.png)

Sparse cities (E = 4V), average ms per run:

| V | Array | Heap | Bellman-Ford | Floyd-Warshall |
|---|---|---|---|---|
| 250 | 0.109 | 0.026 | 0.031 | 32.5 |
| 500 | 0.428 | 0.061 | 0.077 | 249.1 |
| 1,000 | 1.600 | 0.133 | 0.175 | 2,151.2 |
| 2,000 | 6.405 | 0.279 | 0.341 | - |
| 4,000 | 27.13 | 0.728 | 0.879 | - |
| 8,000 | 160.0 | 1.913 | - | - |
| 16,000 | 753.4 | 4.514 | - | - |

Dense cities (E ≈ V²/8), average ms per run:

| V | E | Array | Heap | Bellman-Ford | Floyd-Warshall |
|---|---|---|---|---|---|
| 250 | 7,781 | 0.132 | 0.088 | 0.131 | 33.9 |
| 500 | 31,187 | 0.494 | 0.215 | 0.506 | 274.4 |
| 1,000 | 124,875 | 5.018 | 0.831 | 1.548 | 2,400.0 |
| 2,000 | 499,750 | 9.239 | 3.128 | 6.761 | - |

**Reading it:**
- Doubling V makes array Dijkstra about **4-6× slower** (V², plus cache effects on
  big arrays), Floyd-Warshall about **8× slower** (V³), heap Dijkstra only about
  **2-2.5×** ((V+E) log V).
- At 16,000 junctions heap Dijkstra is **~167× faster** than the array version.
- On dense cities the gap shrinks (array is only ~3× slower), as theory says:
  when E nears V², (V+E) log V is no longer much smaller than V².
- Bellman-Ford looks fast on random cities because of the **early exit**: random
  roads give short routes (few roads each), so it stops after a few passes.
  Experiment 4 shows its true worst case.

## 4. Experiment 2: when does Floyd-Warshall pay off?

`results/charts/fig3_many_queries.png`

![Many queries](../results/charts/fig3_many_queries.png)

One fixed city, V = 500, E = 2,000. Total time to answer Q queries:

| Queries Q | Dijkstra (heap) each time | Floyd-Warshall once + lookups |
|---|---|---|
| 1 | 0.18 ms | 243.9 ms |
| 10 | 0.76 ms | 243.9 ms |
| 100 | 6.4 ms | 243.9 ms |
| 1,000 | 64.2 ms | 244.0 ms |
| 10,000 | 658.9 ms | 244.5 ms |

Floyd-Warshall costs 244 ms once, then each lookup is O(1). Dijkstra costs about
0.066 ms per query. **Break-even ≈ 244 / 0.066 ≈ 3,700 queries.** For a city that
rarely changes and handles thousands of calls between changes, precomputing is
better. When road times change often (traffic), Dijkstra per call is better,
because Floyd-Warshall would have to be rerun every time.

## 5. Experiment 3: greedy vs matching for many patients

`results/charts/fig4_allocation.png`

![Allocation](../results/charts/fig4_allocation.png)

2,000-junction cities, 10 hospitals with 1-3 beds, limit 25 min, average of 20
random cities:

| Patients | Greedy served | Matching served | Greedy ms | Matching ms |
|---|---|---|---|---|
| 5 | 3.4 | 3.4 | 0.0013 | 0.0024 |
| 10 | 6.7 | 6.7 | 0.0019 | 0.0036 |
| 20 | 11.5 | 12.6 | 0.0028 | 0.0071 |
| 30 | 14.2 | 15.6 | 0.0029 | 0.0092 |
| 40 | 15.6 | 16.6 | 0.0039 | 0.0143 |

(Not every patient can be served: some are more than 25 minutes from every
hospital, and there are only about 20 beds in total.)

**Reading it:** with few patients, beds are plentiful and both agree. When
patients compete for beds, matching serves up to **~10% more people**. Both take
microseconds, so the optimal method costs nothing noticeable in practice. The
real cost is the ETA table (one Dijkstra per patient).

## 6. Experiment 4: adversarial worst case

`results/charts/fig2_adversarial_ops.png`

![Adversarial](../results/charts/fig2_adversarial_ops.png)

Chain city numbered `0 - (n-1) - (n-2) - ... - 1`, all roads 1 minute:

| V | Array ops | Heap ops | Bellman-Ford ops | Bellman-Ford ms |
|---|---|---|---|---|
| 500 | 250,998 | 1,498 | 249,998 | 0.65 |
| 1,000 | 1,001,998 | 2,998 | 999,998 | 2.45 |
| 2,000 | 4,003,998 | 5,998 | 3,999,998 | 9.65 |
| 4,000 | 16,007,998 | 11,998 | 15,999,998 | 39.1 |
| 8,000 | 64,015,998 | 23,998 | 63,999,998 | 163.9 |

Bellman-Ford now does almost exactly **V²** operations (2 roads per junction ×
V−1 passes ≈ 2V·V/2), quadrupling every time V doubles: the O(V·E) bound is
reached. Heap Dijkstra stays linear here (about 3V operations) because each
junction is pushed and popped once.

## 7. Conclusion: which algorithm to use

| Situation | Best choice | Why |
|---|---|---|
| One emergency, real road map (sparse) | **Dijkstra (heap)** | Fastest by far; 75 ms for 100,000 junctions |
| Very dense graph | Dijkstra (array) is acceptable | Simple, O(V) memory, gap is small |
| Negative weights (not possible for roads) | Bellman-Ford | Only one of these that handles them |
| Fixed map, thousands of queries | Floyd-Warshall | Pays off after ~3,700 queries at V=500, but needs V² memory |
| Many patients, scarce beds | **Maximum matching** | Serves the most patients; cost is negligible |
