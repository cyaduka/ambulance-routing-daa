# Design: algorithm, correctness and complexity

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

## 7. Comparison plan (what the benchmark measures)

- Same random city given to both versions, fixed seed 42 so runs repeat.
- Sparse cities (E = 4V) of 500 to 16,000 junctions.
- Dense cities (E ≈ V²/8) of 250 to 2,000 junctions.
- Measures: average time of 3 runs (ms) and operation count
  (array: every scan step + every relaxation; heap: every pop + every relaxation).
- Sanity check: both versions must produce identical `dist[]`. The benchmark
  prints a warning if they ever disagree.

Results are in `04_Testing_and_Results.md`.
