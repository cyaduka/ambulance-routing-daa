# Viva and live-change preparation (Phase II)

Phase I's hand trace of Dijkstra is still the most likely question. It is in
`Phase_I/docs/05_Viva_Prep.md`, section 1. Re-do it once before the viva.

## 1. Hand trace: matching on test C1

Roads: A-H1 5, A-H2 10, B-H1 5, B-H2 100. Limit 15. One bed each.
ETAs: A→H1 5, A→H2 10. B→H1 5, B→H2 20 (B→H1→A→H2), which is over 15.

**Greedy:** A takes the nearest, H1. B can only use H1, which is full. Served 1.

**Matching:**
1. `TRY(A)`: H1 free → A in H1.
2. `TRY(B)`: only option H1, which is full. Mark H1 seen and try to move its
   patient A: `TRY(A)`: H1 already seen, next H2 (10 ≤ 15) is free → A moves to H2.
   Now B takes A's old bed in H1.
3. Served 2: A→H2 (10 min), B→H1 (5 min). The path B–H1–A–H2 is the
   **augmenting path**.

## 2. Hand trace: one Floyd-Warshall step

Three junctions: 0-1 4, 1-2 3, 0-2 10.
Start: d[0][2] = 10.
k = 1: d[0][1] + d[1][2] = 4 + 3 = 7 < 10, so d[0][2] = 7 and pred[0][2] = pred[1][2] = 1.
Route 0→2: pred[0][2] = 1, pred[0][1] = 0 → 0, 1, 2.

## 3. Questions and answers

**What's new since Phase I?**
A menu app with validation and bed tracking, two DP algorithms for comparison,
optimal allocation of many patients by maximum matching, 96 tests including a
brute-force oracle, and four experiments with charts.

**Which paradigms does the project use?**
Greedy (Dijkstra, greedy allocation), dynamic programming (Bellman-Ford,
Floyd-Warshall) and augmenting-path matching (a flow technique).

**Why is Dijkstra the default and not Floyd-Warshall?**
One emergency needs routes from one source. Dijkstra (heap) does that in
O((V+E) log V). Floyd-Warshall computes all pairs in O(V³) with V² memory; it
only pays off after about 3,700 queries on a 500-junction fixed map.

**What is the DP recurrence in Bellman-Ford?**
d_k(v) = min(d_{k-1}(v), min over roads (u,v) of d_{k-1}(u) + w). After V−1
rounds, every shortest route (at most V−1 roads) is found.

**And in Floyd-Warshall?**
D_k[i][j] = min(D_{k-1}[i][j], D_{k-1}[i][k] + D_{k-1}[k][j]): the best route
using only the first k junctions as stops.

**Why must `k` be the outer loop in Floyd-Warshall?**
The DP adds one allowed stop at a time. With `k` inside, d[i][k] might be used
before it is final, and some answers come out wrong.

**Why was Bellman-Ford so fast on random cities?**
The early exit: if a pass changes nothing, it stops. Random cities have short
routes (few roads each), so it stops after a few passes. The chain city in
Experiment 4 forces all V−1 passes and shows the real O(V·E).

**Why doesn't greedy allocation work for many patients?**
An early patient may take the only bed that a later patient can reach, when the
early patient had other options. Greedy never undoes a choice. In the rush-hour
scenario greedy serves 5 of 8, matching 8 of 8.

**What is an augmenting path?**
A path from an unplaced patient, alternating "could go to" and "is placed at"
links, ending at a hospital with a free bed. Flipping it places one more
patient without unplacing anyone.

**How do you know matching is optimal?**
Berge's theorem: a matching is maximum exactly when no augmenting path exists.
My code searches for one for each patient. Test E1 also compares it with brute
force on 500 random cases, and it always equals the maximum.

**Complexity of matching?**
O(I·H) per patient search (each hospital visited once per search), so O(I²·H)
total, plus building the ETA table with one Dijkstra per patient.

**How do beds with capacity more than 1 fit a matching?**
A hospital with c beds acts like c separate one-bed hospitals. The code keeps a
list of patients per hospital instead of making copies.

**Is your allocation problem NP-hard?**
No. Maximum bipartite matching (and max-flow) is in P. It would become NP-hard
if one ambulance had to pick up several patients in one trip, which is a
Travelling Salesperson problem.

**Give a reduction for that.**
Take any TSP instance. Make each city a patient junction and use TSP distances as
road times. The shortest ambulance tour that visits every patient and returns is
exactly the shortest TSP tour. So solving it fast would solve TSP fast.

**How did you test correctness?**
Expected outputs by hand for 18 case files (run with all four algorithms),
300 random cities where all algorithms must agree and every route is re-walked,
and a brute-force oracle for allocation on 500 random cases.

**What is the biggest input you tested?**
100,000 junctions and 400,000 roads in the test suite (75 ms with heap
Dijkstra), and the 50,000-junction stress scenario in the app.

**What happens if two hospitals have the same ETA?**
More free beds wins, then the smaller junction number, so results never depend
on file order.

**What are the main limitations?**
Fixed road times, bed counts not shared between dispatchers, no medical
severity, ambulance base not modelled, matching maximises count but not total
time.

**What did you learn from the experiments?**
Theory matched measurements: V² grows 4× per doubling, V³ 8×, (V+E) log V
about 2×. The only surprise (Bellman-Ford's speed) had a clear reason.

## 4. Practice live changes

Try each on a copy of the folder, run `make test` to see what changes, then undo.

**a) Make roads one-way.**
`graph.cpp`, in `loadCity`, delete `city.adj[v].push_back({(int)u, (int)w});`.
All 96 tests still pass, because every expected route happens to follow roads in
the direction they are written. Explain why that means the tests don't cover
one-way roads, then add a case that does (for example a road written `1 0 5`
that the route must use from 0 to 1).

**b) Only consider hospitals within 30 minutes for a single dispatch.**
`core.cpp`, in `chooseHospital`, add `if (dist[h.node] > 30) continue;` next to
the "full" check.

**c) Show how many junctions were reachable after a dispatch.**
`main.cpp`, in `dispatchAction`, after `computeRoutes`, count entries of `dist`
not equal to `INF` and print it.

**d) Make greedy allocation serve patients nearest-first instead of arrival order.**
`allocation.cpp`, in `greedyAllocate`, build an index list of patients sorted by
their smallest ETA and loop over that list instead of `0..I-1`.

**e) "Bug: Floyd-Warshall gives wrong routes."**
Inject it by changing `pred[i][j] = pred[k][j];` to `pred[i][j] = k;`. Run
`make test`: Floyd-Warshall fails cases 01 and 02 and the route check D2, because
some routes skip junctions. Explain why
`pred[k][j]` is right (it is the junction just before j, not the stop k).

**f) "Bug: Bellman-Ford misses some routes."**
Change `pass <= city.n - 1` to `pass < city.n - 1`. `make test` shows Bellman-Ford
failing cases 07 and 11 (2-junction cities now get 0 passes) and the random
check D1. Explain why exactly V−1 passes are needed.

**g) Add a menu option that lists all hospitals sorted by ETA from an incident.**
Run `computeRoutes` with `heap`, copy the hospitals, sort them by `dist[node]`
(your own merge sort if asked), print each with its ETA.

**h) Change the default time limit from 60 to 30.**
`main.cpp`, `allocateAction`: change both the prompt text and the default value
in `readNumber(...)`.

## 5. On the day

1. `make test` → 96 / 96.
2. Run the 10-minute demo script in `START_HERE.md`.
3. Show the four charts and give each one-line conclusion:
   - fig1: heap Dijkstra wins on road maps, ~167× at 16,000 junctions;
   - fig2: Bellman-Ford's worst case really is quadratic;
   - fig3: Floyd-Warshall only pays off after a few thousand queries;
   - fig4: matching serves up to ~10% more patients when beds are scarce.
