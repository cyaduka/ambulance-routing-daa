# Code walkthrough

Each file has one job, so algorithms can be swapped and compared fairly.

```
main.cpp (menu) ──► graph.cpp (load + validate)
      │
      ├──► dispatch.cpp ──► core.cpp (Dijkstra x2, chooseHospital) ──► minheap.h
      │                └──► dp.cpp   (Bellman-Ford, Floyd-Warshall)
      ├──► allocation.cpp (ETA table, greedy, matching) ──► core.cpp
      └──► benchmark.cpp  (random cities, experiments)

bench.cpp ──► benchmark.cpp          tests/run_tests.cpp ──► everything
```

| File | Lines (approx.) | Job |
|---|---|---|
| `graph.h/.cpp` | 150 | City model, city-file and incident-file loaders with validation |
| `core.h/.cpp` | 130 | Dijkstra (array, heap), hospital choice (unchanged since Phase I) |
| `minheap.h` | 50 | Hand-written binary min-heap |
| `dp.h/.cpp` | 85 | Bellman-Ford, Floyd-Warshall |
| `dispatch.h/.cpp` | 90 | Pick an algorithm by name, rebuild route, format answer |
| `allocation.h/.cpp` | 160 | Many patients: ETA table, greedy, maximum matching |
| `benchmark.h/.cpp` | 270 | Random city generator, city writer, 4 experiments |
| `main.cpp` | 445 | Menu app with validated input; old one-shot command |
| `bench.cpp` | 20 | Runs the experiments from the command line |
| `tests/run_tests.cpp` | 340 | 96 automated checks |

---

## `graph.h`: the data model

```cpp
struct Edge     { int to; int minutes; };
struct Hospital { int node; int freeBeds; };
struct City {
    int n;                              // junctions 0..n-1
    vector<vector<Edge>> adj;           // adj[u] = roads leaving u
    vector<Hospital> hospitals;
    int incident;
};
```
`adj[u]` is the **adjacency list** of junction `u`. A two-way road between 2 and
4 is stored twice: once in `adj[2]` and once in `adj[4]`.

---

## `graph.cpp`: loading and validating

Two steps:

1. **`readTokens`** reads the file line by line, cuts off anything after `#`,
   and turns every word into a number with `stoll`. If a word is not a whole
   number (like `one` or `4x`), it reports the line number.
2. **`loadCity`** takes those numbers in order using a small helper `next()`.
   `next()` fails cleanly with "file ended early" if numbers run out.

Checks it makes, each with its own error message:

| Check | Why |
|---|---|
| 1 ≤ n ≤ 1,000,000 | Need at least one junction; keeps memory bounded |
| m ≥ 0 | Can't have negative roads |
| road junctions in 0..n-1 | Otherwise `adj[u]` would be out of bounds and crash |
| minutes ≥ 0 | **Dijkstra is wrong with negative weights** |
| minutes ≤ 10⁹ | Fits in `int` |
| hospital junction exists, beds ≥ 0 | Same reasons |
| incident junction exists | Source must be valid |
| no extra numbers | Catches a wrong road count |

Validation lives here, before any algorithm runs, so `core.cpp` can assume the
input is clean.

---

## `core.h`: the contracts

- `INF = LLONG_MAX / 4`: big enough to mean "unreachable", small enough that
  `INF + minutes` does not overflow.
- `g_opCount`: a global counter the benchmark resets and reads. It counts work
  done, which is a fairer measure than time alone.
- Three functions, each documented with what it returns and its complexity.

---

## `core.cpp`: the core algorithms (know this one by heart)

### `dijkstraArray`

```cpp
dist.assign(city.n, INF);            // everything unknown
parent.assign(city.n, -1);           // no route yet
vector<bool> visited(city.n, false);
dist[src] = 0;                       // the incident is 0 minutes away
```

```cpp
for (int round = 0; round < city.n; round++) {
    int u = -1;
    for (int v = 0; v < city.n; v++)                       // O(V) scan
        if (!visited[v] && (u == -1 || dist[v] < dist[u])) u = v;
```
Finds the unvisited junction with the smallest distance. `u == -1` handles "no
candidate chosen yet".

```cpp
    if (u == -1 || dist[u] == INF) break;
```
If the closest unvisited junction is at INF, nothing else can be reached. Stop
early instead of wasting rounds.

```cpp
    visited[u] = true;
```
**The greedy step.** `dist[u]` is now final (see the proof in `02_Design.md`).

```cpp
    for (const Edge& road : city.adj[u])
        if (dist[u] + road.minutes < dist[road.to]) {
            dist[road.to] = dist[u] + road.minutes;
            parent[road.to] = u;
        }
```
**Relaxation:** if going through `u` is quicker than the best known way to
`road.to`, take it and remember we came from `u`.

### `dijkstraHeap`

Same idea, but the "find the closest" scan is replaced by the heap.

```cpp
MinHeap heap;
heap.push(0, src);
while (!heap.empty()) {
    std::pair<long long, int> top = heap.pop();   // closest junction, O(log V)
    long long d = top.first;
    int u = top.second;
    if (d > dist[u]) continue;                    // stale: u was improved after this push
```
Why stale entries exist: if junction 1 is first pushed with distance 4 and
later improved to 3, it gets pushed again as (3, 1). The old (4, 1) is still in
the heap. When it finally pops, `4 > dist[1] = 3`, so it is skipped.

```cpp
    for (const Edge& road : city.adj[u])
        if (d + road.minutes < dist[road.to]) {
            dist[road.to] = d + road.minutes;
            parent[road.to] = u;
            heap.push(dist[road.to], road.to);   // push the improved distance
        }
}
```

### `chooseHospital`

Loops through every hospital once:
1. Skip it if `dist[node] == INF` (unreachable) or `freeBeds <= 0` (full).
2. The first one that survives becomes `best`.
3. A later one replaces `best` if it is **faster**, or equally fast with **more
   beds**, or equal on both with a **smaller junction number**.

Returns the index into `city.hospitals`, or -1 for "none".

---

## `minheap.h`: the hand-written priority queue

A binary heap stored in an array `a`, where `a[0]` is always the smallest.
For the item at index `i`: parent is `(i-1)/2`, children are `2i+1` and `2i+2`.

- **push:** put the new item at the end, then **sift up**: while it is smaller
  than its parent, swap them. At most log V swaps.
- **pop:** remember `a[0]`, move the last item to the top, then **sift down**:
  swap it with its smaller child while that child is smaller. At most log V swaps.

No library priority queue is used, so the whole algorithm is our own code.

---

---

## `dp.cpp`: Bellman-Ford and Floyd-Warshall

### `bellmanFord`
```cpp
for (int pass = 1; pass <= city.n - 1; pass++) {
    bool changed = false;
    for (int u = 0; u < city.n; u++) {
        if (dist[u] == INF) continue;          // can't relax from an unreached junction
        for (const Edge& road : city.adj[u])
            if (dist[u] + road.minutes < dist[road.to]) { ...; changed = true; }
    }
    if (!changed) break;                       // early exit
}
```
Each pass relaxes **every** road (Dijkstra relaxes each road once, in the right
order). Skipping `dist[u] == INF` also avoids adding to "infinity".

### `floydWarshall`
1. Refuses cities over `FLOYD_MAX_JUNCTIONS` (3,000) because it needs V² memory.
2. Base table: 0 on the diagonal, the **smallest** of any parallel roads, INF
   elsewhere. Self-loops are ignored (they never help).
3. Triple loop `k, i, j`. **`k` must be the outer loop:** the DP adds one allowed
   stop at a time. Putting `k` inside gives wrong answers (a classic viva question).
4. `if (d[i][k] == INF) continue;` skips a whole row that can't use `k`.
5. `pred[i][j] = pred[k][j]` because the new best route to `j` ends the same way
   as the best route from `k` to `j`.

---

## `dispatch.cpp`: choosing an algorithm by name

- **`computeRoutes(city, src, algo, dist, parent, error)`** calls the right
  function. For `floyd` it computes the full tables and copies row `src` into
  `dist` and `pred[src]` into `parent`, so the rest of the program treats every
  algorithm the same way.
- **`buildRoute`** follows `parent[]` back from the hospital and reverses.
- **`runDispatch`** = computeRoutes + chooseHospital + formatting. It is used by
  the one-shot command and by the tests.

---

## `allocation.cpp`: many patients

- **`buildEtaTable`** runs heap Dijkstra once from each incident and stores the
  time to every hospital: `eta[i][h]`.
- **`greedyAllocate`** copies the bed counts into `bedsLeft`, then for each
  patient in order picks the nearest hospital that still has a bed and is within
  the limit (same tie rule as `chooseHospital`) and uses one bed.
- **`matchingAllocate`** builds `options[i]`: hospitals patient `i` can reach in
  time, sorted nearest first. Then for each patient it calls `tryPlace`.
- **`Matcher::tryPlace(i, seen)`** is the augmenting-path search:
  - free bed at `h` → place `i`, done;
  - `h` full → for each patient `j` at `h`, try to move `j` elsewhere
    (recursive call). If `j` moves, `i` takes `j`'s place (`j = i;` overwrites
    that slot in `patients[h]`).
  - `seen[h]` prevents visiting the same hospital twice in one search, which
    guarantees it terminates.
- **`summarise`** counts served patients and total ETA.

---

## `main.cpp`: the menu app

- **Input helpers:** `readLine` (trims spaces and Windows `\r`, exits cleanly at
  end of input), `readNumber(prompt, lo, hi, allowDefault, def)` keeps asking
  until it gets a whole number in range, `readYesNo` accepts only y or n.
  Every number the user types goes through these, so bad input never crashes it.
- **`AppState`** holds the loaded city, its path and the last result as CSV
  lines (for option 9).
- **One function per menu option:** `loadCityAction`, `showCityAction`,
  `dispatchAction`, `allocateAction`, `compareAction`, `updateBedsAction`,
  `generateAction`, `benchmarkAction`, `exportAction`.
- **`dispatchAction`** times the chosen algorithm with `std::chrono`, prints
  the route, explains *why* when no hospital fits (none exist / none reachable /
  all full), and can admit the patient (bed count goes down by one).
- **`compareAction`** runs all four algorithms, checks each `dist[]` equals the
  heap Dijkstra result, and skips any algorithm that would take too long on a
  huge city.
- **`main`** decides the mode: no arguments → menu; `--echo` → menu that also
  prints typed input (used to record the demo transcripts); `<file> [algo]` →
  the Phase I one-shot command.

---

## `benchmark.cpp`: experiments

- **`randomCity(n, m, hospitals, rng)`**: a random tree first (every junction
  reachable), then random extra roads; times 1 to 30 minutes; hospitals with 1
  to 3 beds. A fixed seed makes every run repeatable.
- **`writeCityFile`** writes a city in the normal file format (each road once).
- **Experiment 1** `shortestPaths`: all four algorithms on sparse (E = 4V) and
  dense (E ≈ V²/8) cities, checking they agree. Floyd-Warshall stops at 1,000
  and Bellman-Ford at 4,000 junctions to keep the run short.
- **Experiment 2** `manyQueries`: Q random queries answered by Dijkstra each time
  vs one Floyd-Warshall run plus table lookups.
- **Experiment 3** `allocation`: greedy vs matching, 20 random cities per row.
- **Experiment 4** `adversarial`: the chain city `0 - (n-1) - (n-2) - ... - 1`.
  Bellman-Ford scans junctions in number order, so each pass only extends the
  known part of the chain by one junction, forcing all V−1 passes.

---

## `tests/run_tests.cpp`: 96 checks in six parts

| Part | What | Checks |
|---|---|---|
| A | 18 case files × 4 algorithms + missing file | 73 |
| B | Incident-file loader (valid and 5 invalid files) | 6 |
| C | Hand-made allocation cases (greedy trap, beds, unreachable, limit 0, no hospitals, full hospital) | 9 |
| D | 300 random cities: all algorithms agree; every route is re-walked and its length checked | 2 |
| E | 500 random allocations vs a brute-force oracle | 3 |
| F | Stress: 100,000 junctions and 400,000 roads | 3 |

The brute-force oracle (`bruteForceMax`) tries every possible hospital (or none)
for every patient. It is exponential, so only used on tiny inputs, but it is
obviously correct, which makes it a trustworthy judge for the matching code.
