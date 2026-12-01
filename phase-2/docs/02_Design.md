# Design: algorithms, correctness and complexity

Sections 1-6 are the Phase I core (single patient, Dijkstra). Sections 7-11 are new in Phase II.

## 1. Modelling the problem as a graph

| Real world | In the program |
|---|---|
| Junction | Vertex numbered 0 .. V-1 |
| Road | Undirected edge with weight = travel minutes |
| Hospital | Vertex + number of free beds |
| Incident | The source vertex |

"Fastest route to a hospital" becomes **single-source shortest paths** from the
incident vertex. Because all weights are non-negative, Dijkstra is the right tool.

## 2. Data structures

| Structure | Where | Why |
|---|---|---|
| Adjacency list `vector<vector<Edge>>` | `graph.h` | Uses O(V + E) memory. A matrix would need V² cells (16,000² = 256 million). |
| `dist[]` (long long) | `core.cpp` | Best known minutes to each junction. `long long` so long routes can't overflow. |
| `parent[]` | `core.cpp` | The junction we came from. Following it backwards rebuilds the route. |
| `visited[]` | array version | Marks junctions whose distance is final. |
| Binary min-heap | `minheap.h` | Gives the closest junction in O(log V) instead of scanning all V. |

`INF` is `LLONG_MAX / 4`, so `INF + minutes` can never overflow.

## 3. Pseudocode

### Dijkstra, array version
```
DIJKSTRA-ARRAY(G, s)
  for each vertex v: dist[v] = INF, parent[v] = NIL, visited[v] = false
  dist[s] = 0
  repeat V times:
      u = unvisited vertex with smallest dist          // O(V) scan
      if no such u or dist[u] = INF: stop              // rest unreachable
      visited[u] = true                                // dist[u] is final
      for each edge (u, v, w):
          if dist[u] + w < dist[v]:                    // relaxation
              dist[v] = dist[u] + w
              parent[v] = u
```

### Dijkstra, heap version
```
DIJKSTRA-HEAP(G, s)
  for each vertex v: dist[v] = INF, parent[v] = NIL
  dist[s] = 0
  H = empty min-heap;  PUSH(H, (0, s))
  while H not empty:
      (d, u) = POP-MIN(H)
      if d > dist[u]: continue                         // stale entry, skip
      for each edge (u, v, w):
          if d + w < dist[v]:
              dist[v] = d + w
              parent[v] = u
              PUSH(H, (dist[v], v))
```
Instead of a "decrease-key" operation, a junction is simply pushed again with
its new, smaller distance. The old entry stays in the heap and is skipped when
popped. This is called **lazy deletion**.

### Hospital choice
```
CHOOSE-HOSPITAL(hospitals, dist)
  best = NIL
  for each hospital h:
      if dist[h.node] = INF or h.freeBeds = 0: skip
      if best = NIL, or h is faster than best,
         or same ETA and more beds, or same ETA, same beds and smaller junction:
          best = h
  return best
```

### Route rebuilding
```
ROUTE(parent, t):  start at t, follow parent[] until NIL, then reverse the list
```

## 4. Why Dijkstra (and not something else)

| Option | Verdict |
|---|---|
| BFS | Only correct when every road takes the same time. |
| **Dijkstra** | Correct for non-negative weights and fast. **Chosen.** |
| Bellman-Ford | Handles negative weights, but O(V·E). Road times are never negative, so the extra cost buys nothing. |
| Floyd-Warshall | All pairs in O(V³). Useful if the map is fixed and we answer thousands of queries, but far too slow to recompute for one call on a large city. |
| Try every path | Exponential. Impossible beyond tiny maps. |

Dijkstra belongs to the **greedy** paradigm: at each step it permanently fixes
the closest unfinished junction and never revisits that choice.

## 5. Correctness

**Invariant:** when a junction `u` is marked visited (or popped as not stale),
`dist[u]` equals the true shortest distance from the source.

**Proof sketch (by contradiction):**
1. Suppose `u` is the first junction fixed with a wrong (too large) value.
2. Take a real shortest path from `s` to `u`. It starts inside the visited set
   (at `s`) and must leave it somewhere: let `y` be the first unvisited junction
   on it and `x` the visited one just before it.
3. `x` was fixed correctly (u is the first wrong one), and when `x` was fixed the
   road `x→y` was relaxed, so `dist[y]` = true distance to `y`.
4. `y` comes before `u` on a shortest path and weights are **non-negative**, so
   true(y) ≤ true(u) < dist[u].
5. So `dist[y] < dist[u]`, which means the algorithm should have picked `y`
   before `u`. Contradiction.

Step 4 is exactly where a **negative road would break the proof**. That is why
the loader rejects negative times.

**Termination:** the array version runs at most V rounds. In the heap version
each push comes from a strict improvement of some `dist[v]`, so there are at
most E pushes and the loop ends.

**Hospital choice** is correct because it looks at every hospital once and keeps
the best under a total order (ETA, then beds, then junction number).

## 6. Complexity

Let V = junctions, E = roads, H = hospitals.

| Part | Time | Extra space |
|---|---|---|
| Loading the file | O(V + E + H) | O(V + E) adjacency list |
| Dijkstra, array | O(V² + E) = **O(V²)** | O(V) for dist, parent, visited |
| Dijkstra, heap | **O((V + E) log V)** | O(V + E): heap can hold up to E entries |
| Choose hospital | O(H) | O(1) |
| Rebuild route | O(V) worst case | O(V) |

Best / worst cases:
- Array version: always Θ(V²) for a connected city, because every round scans
  all V junctions. If the incident is cut off from everything, it stops after
  one round: Θ(V).
- Heap version: the worst case is when almost every relaxation succeeds, giving
  about E pushes: Θ((V + E) log V). In practice far fewer pushes happen.

**Which to use:** a real road network is **sparse** (each junction has 2 to 5
roads, so E ≈ 4V). There the heap version is O(V log V) against O(V²), which is a
huge difference. The array version only wins when the graph is so dense that
E ≈ V², because then (V + E) log V ≈ V² log V.

## 7. Bellman-Ford (dynamic programming)

**Idea.** Let `d_k(v)` be the shortest time to `v` using at most `k` roads. Then
`d_k(v) = min(d_{k-1}(v), min over roads (u,v,w) of d_{k-1}(u) + w)`.
A shortest route never repeats a junction, so it has at most V−1 roads, and
`d_{V-1}` is the answer. Each "pass" over all roads computes the next `k`.

```
BELLMAN-FORD(G, s)
  dist[v] = INF, parent[v] = NIL for all v;  dist[s] = 0
  for pass = 1 to V-1:
      changed = false
      for each road (u, v, w):                 // both directions
          if dist[u] + w < dist[v]:
              dist[v] = dist[u] + w;  parent[v] = u;  changed = true
      if not changed: stop                     // early exit
```

- **Correctness:** by induction on `pass`: after pass `k`, `dist[v] <= d_k(v)`,
  and `dist[v]` is always the length of some real route, so never too small.
- **Time:** O(V·E) worst case, O(E) best case (early exit after one quiet pass).
  On random cities it stops after a few passes, which is why it looks fast in
  Experiment 1. The chain city in Experiment 4 forces all V−1 passes.
- **Space:** O(V).
- **Why keep it:** it works with negative road weights (Dijkstra does not), so it
  is the standard check. Our roads are never negative, so in this product it is a
  comparison baseline, not the default.

## 8. Floyd-Warshall (dynamic programming, all pairs)

**Idea.** Let `D_k[i][j]` be the shortest time from `i` to `j` using only
junctions `0..k-1` as stops in between. Then
`D_k[i][j] = min(D_{k-1}[i][j], D_{k-1}[i][k] + D_{k-1}[k][j])`.
One table is updated in place.

```
FLOYD-WARSHALL(G)
  d[i][j] = 0 if i = j, w if a road i-j exists (smallest if several), else INF
  pred[i][j] = i if a road i-j exists, else NIL
  for k = 0 to V-1:
    for i = 0 to V-1:
      for j = 0 to V-1:
        if d[i][k] + d[k][j] < d[i][j]:
          d[i][j] = d[i][k] + d[k][j];  pred[i][j] = pred[k][j]
```

- `pred[i][j]` is the junction just before `j` on the best route from `i`, so row
  `pred[src]` works exactly like Dijkstra's `parent[]` to rebuild the route.
- **Time:** Θ(V³) always. **Space:** Θ(V²) for the two tables, so the app
  limits it to 3,000 junctions (2 × 9 million entries).
- **When it is worth it:** it answers *every* incident-to-hospital question at
  once. If the map is fixed and there are many queries, the one-time cost is
  spread out. Experiment 2 measures the break-even point.

## 9. Many patients at once: the allocation problem

**Input:** incidents `P1..PI` (one patient each), hospitals `H1..HH` with free
beds `c_h`, a time limit `T` (for example the golden hour). `eta[i][h]` is the
shortest time from incident `i` to hospital `h` (one Dijkstra per incident).

**Goal:** give beds to as many patients as possible, each within `T`, without
exceeding any hospital's beds.

**Model:** a bipartite graph. Left side: patients. Right side: hospitals with
capacity `c_h`. An edge `i — h` exists when `eta[i][h] <= T`. A valid plan is a
**capacitated matching**; we want a **maximum** one.

### 9a. Greedy allocation

```
GREEDY(patients in arrival order)
  for each patient i:
     h = nearest hospital with beds left and eta[i][h] <= T
     if h exists: assign i to h, beds[h]--     // never undone
```
O(I·H). Fast and natural, but **not optimal**: an early patient can take the
only bed a later patient could reach (see test C1 and the rush-hour scenario,
where greedy serves 5 of 8 and matching serves 8 of 8).

### 9b. Maximum matching with augmenting paths

```
MATCH(patients)
  for each patient i:
     seen[h] = false for all h
     TRY(i)

TRY(i):
  for each hospital h with eta[i][h] <= T, nearest first:
     if seen[h]: continue
     seen[h] = true
     if h has a free bed: put i in h; return true
     for each patient j currently in h:
        if TRY(j):                // j can move to another hospital
           replace j by i in h; return true
  return false
```

**Correctness (Berge's theorem):** a matching is maximum exactly when no
*augmenting path* exists, meaning a path that starts at an unmatched patient,
alternates unused and used edges, and ends at a hospital with a free bed. `TRY`
searches for such a path, and if it finds one it flips it, adding one patient.
A hospital with `c` beds behaves like `c` copies of a one-bed hospital, so the
classic theorem still applies. When a patient's search fails, it would still
fail later (no later step creates a path for it), so one search per patient is
enough. Test E1 confirms the result equals brute force on 500 random cases.

**Time:** each `TRY` from the top visits each hospital at most once (`seen`) and
looks at each placed patient at most once per visited hospital, so O(I·H) per
patient and **O(I²·H)** total. Space O(I·H) for the `eta` table and options.

**Note on ETA:** matching maximises the *number* served, not total ETA. Trying
nearer hospitals first keeps times low in practice, but minimising total ETA
among all maximum plans needs **min-cost flow** (listed as future work).

## 10. Paradigm map and complexity summary

| Module | Paradigm | Time | Extra space |
|---|---|---|---|
| Load city | - | O(V + E + H) | O(V + E) |
| Dijkstra (array) | Greedy | O(V²) | O(V) |
| Dijkstra (heap) | Greedy | O((V + E) log V) | O(V + E) |
| Bellman-Ford | DP | O(V·E) | O(V) |
| Floyd-Warshall | DP | Θ(V³) | Θ(V²) |
| Choose hospital | Linear scan | O(H) | O(1) |
| ETA table | I × Dijkstra (heap) | O(I (V + E) log V) | O(I·H) |
| Greedy allocation | Greedy | O(I·H) | O(H) |
| Matching allocation | Augmenting paths | O(I²·H) | O(I·H) |
| Binary heap push / pop | - | O(log n) | - |

**Recurrence (heap sift-down):** `T(n) = T(n/2) + O(1)` along one root-to-leaf
path, so `T(n) = O(log n)` (Master theorem case 2 with a = 1, b = 2).

## 11. Complexity classes

- **Shortest path** (decision version: "is there a route of at most T
  minutes?") is in **P**: Dijkstra decides it in polynomial time.
- **Maximum allocation with capacities** is in **P**: it is a bipartite
  matching (equivalently a max-flow) problem.
- **One ambulance collecting several patients in one trip** and finding the
  shortest tour is the **Travelling Salesperson Problem**, which is
  **NP-hard** (its decision version is NP-complete). Reduction idea: given a TSP
  instance on cities, make each city a patient junction with the TSP distances
  as road times; a shortest ambulance tour visiting all patients and returning
  is exactly a shortest TSP tour. So the multi-pickup version cannot be solved
  exactly in polynomial time unless P = NP, which is why this product sends one
  ambulance per patient.
