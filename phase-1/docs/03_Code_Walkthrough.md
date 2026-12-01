# Code walkthrough

The program is split so that each file has one job. That is what "modular
structure" in the rubric means, and it lets the two Dijkstra versions be swapped
fairly.

```
main.cpp ──► graph.cpp (load file) ──► dispatch.cpp ──► core.cpp (Dijkstra, choose)
                                                            └── minheap.h
bench.cpp ──► core.cpp           run_tests.cpp ──► graph.cpp + dispatch.cpp
```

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

## `dispatch.cpp`: from numbers to an answer

- **`buildRoute(parent, target)`** starts at the hospital, follows `parent[]`
  back to the incident (whose parent is -1), then reverses the list.
  Example: parent of 4 is 3, of 3 is 1, of 1 is 2, of 2 is 0 →
  [4, 3, 1, 2, 0] → reversed → 0 2 1 3 4.
- **`runDispatch(city, algo)`** runs the chosen Dijkstra, calls
  `chooseHospital`, and formats `HOSPITAL / ETA / ROUTE` or `NO_HOSPITAL`.

---

## `main.cpp`: the command-line program

Checks the arguments (`<file> [array|heap]`, default `array`), loads the city,
prints `ERROR: ...` on bad input, otherwise prints `runDispatch`'s answer.

---

## `tests/run_tests.cpp`: automatic testing

For every `tests/cases/*.txt`, it runs **both** algorithms, compares the output
with the matching `.expected` file, and prints `PASS` or `FAIL` with the
difference. It also tests a file that does not exist. Running both versions on
every case also proves the two implementations agree.

---

## `src/bench.cpp`: the experiment

1. **`randomCity(n, m)`** first connects every junction `v` to a random earlier
   junction (this builds a random tree, so the city is connected), then adds
   random extra roads up to `m`. Road times are 1 to 30 minutes.
2. **`timeIt`** runs an algorithm 3 times, returns the average milliseconds and
   the average operation count.
3. For each size, both versions run on the **same** city and their `dist[]`
   arrays are compared.
4. Output is CSV, so it can be pasted into Excel to draw a graph.

Seed 42 is fixed, so anyone rerunning gets the same cities.
