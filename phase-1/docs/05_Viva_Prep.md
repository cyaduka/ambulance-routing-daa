# Viva and live-task preparation

## 1. Hand trace of the sample city (test 01)

Roads: A-B 4, A-C 2, C-B 1, B-D 5, C-D 8, D-E 3, C-E 10. Incident at A.
Hospitals: D (0 beds, full), E (2 beds). Numbers: A=0 B=1 C=2 D=3 E=4.

Draw it like this (number = minutes):
```
A ──4── B ──5── D ──3── E
 \     /        /       /
  2   1        8      10
   \ /        /       /
    C ───────┴───────┘     (C-D is 8, C-E is 10)
```

| Step | Pick (dist) | dist A | B | C | D | E | What changed |
|---|---|---|---|---|---|---|---|
| start | | 0 | ∞ | ∞ | ∞ | ∞ | |
| 1 | A (0) | **0** | 4 | 2 | ∞ | ∞ | B via A, C via A |
| 2 | C (2) | 0 | 3 | **2** | 10 | 12 | B improved 4→3 via C; D, E via C |
| 3 | B (3) | 0 | **3** | 2 | 8 | 12 | D improved 10→8 via B |
| 4 | D (8) | 0 | 3 | 2 | **8** | 11 | E improved 12→11 via D |
| 5 | E (11) | 0 | 3 | 2 | 8 | **11** | done |

parent: B←C, C←A, D←B, E←D.
D is closer (8) but **full**, so choose E: ETA 11, route A→C→B→D→E = `0 2 1 3 4`.

Practise this on paper until you can do it in under 3 minutes without notes.

## 2. Write it from memory (the 8-mark live task)

Close everything, open a blank file, and write `dijkstraArray`. Check it by
pasting it into `src/core.cpp` and running `make test`. Memory hooks:

1. **Init:** dist = INF, parent = -1, visited = false, dist[src] = 0.
2. **Loop V times:** *find* the smallest unvisited, *stop* if INF, *mark* visited.
3. **Relax:** for each road, if dist[u] + w < dist[v], update dist and parent.

Three words: **find, mark, relax.**

## 3. Likely questions and answers

**What problem does your project solve?**
Picks the hospital with a free bed that an ambulance can reach fastest, and gives
the route. The user is an emergency dispatcher.

**Which DAA paradigm is this?**
Greedy. Dijkstra always fixes the closest unfinished junction and never changes
that decision.

**Why is greedy correct here?**
Because all road times are non-negative. Any other path to the chosen junction
must go through a junction that is at least as far away, so it can't be shorter.

**What happens with a negative road?**
Dijkstra can fix a junction too early and give a wrong answer. Bellman-Ford would
be needed. Our loader rejects negative times with an error.

**What is relaxation?**
Checking whether going through `u` gives a shorter way to `v`, and updating
`dist[v]` and `parent[v]` if it does.

**Time complexity of each version?**
Array: O(V²). Heap: O((V + E) log V).

**Space complexity?**
Array: O(V) extra (dist, parent, visited). Heap: O(V + E), because the heap can
hold up to one entry per successful relaxation. The graph itself is O(V + E).

**Why is the heap version faster?**
Finding the closest junction costs O(log V) instead of O(V). On sparse road
maps (E ≈ 4V) that changes V² into roughly V log V. Our benchmark shows ~105×
at 16,000 junctions.

**When would the array version be better?**
On very dense graphs where E is close to V², because then (V + E) log V is
bigger than V².

**What is a stale heap entry?**
An old copy of a junction left in the heap after we found a shorter distance and
pushed it again. When it pops, its distance is bigger than `dist[u]`, so we skip it.

**Why not use `std::priority_queue`?**
The rules say the core algorithm and its key structure should be our own, so
`minheap.h` is written by hand.

**How is the route rebuilt?**
Start at the hospital, follow `parent[]` back to the incident, reverse the list.

**Why `long long` for distances?**
A route can add up many roads of up to 10⁹ minutes, which overflows `int`.

**Why is INF = LLONG_MAX / 4 and not LLONG_MAX?**
`dist[u] + minutes` would overflow if `dist[u]` were LLONG_MAX.

**Why an adjacency list instead of a matrix?**
A list uses O(V + E) memory. A matrix needs V² cells: 256 million for 16,000
junctions.

**How did you test it?**
19 cases: normal, boundary (one junction, unreachable, all full, no hospitals,
zero-minute road, ties), adversarial (direct road slower than a detour, parallel
roads, self-loop) and invalid input. Each runs on both versions, and all 37
checks pass. Plus a stress benchmark up to 16,000 junctions.

**How do you know both versions are correct on big inputs?**
The benchmark compares their `dist[]` arrays on every random city and warns if
they differ. They never differ.

**What if two hospitals have the same ETA?**
More free beds wins. If that's equal too, the smaller junction number wins, so
the answer is always the same for the same input.

**What are the limitations?**
Fixed traffic times, one incident at a time, bed counts are a snapshot, no
severity or hospital type, ambulance base not modelled.

**What will you add in Phase II?**
A menu-driven interface, several ambulances and incidents (bipartite matching),
Floyd-Warshall for precomputed routes on a fixed map as a third comparison, and
a capacity-shock scenario.

## 4. Practice live tasks (try each, then undo)

The evaluator may ask for a small change. Try these on a copy of the folder.

**a) "Make roads one-way."**
In `graph.cpp`, delete the line `city.adj[v].push_back({(int)u, (int)w});`.
Then the route in test 01 may change. Explain why.

**b) "Reject any hospital more than 30 minutes away."**
In `chooseHospital`, add `if (dist[h.node] > 30) continue;` next to the other
skips.

**c) "Print the ETA to every hospital."**
In `runDispatch` (`dispatch.cpp`), after Dijkstra, loop over `city.hospitals`
and print `node` and `dist[node]` (print "unreachable" if it equals INF).

**d) "Count how many junctions are reachable."**
After Dijkstra, count entries in `dist` that are not INF.

**e) "There's a bug: the route is printed backwards."**
Look in `buildRoute`: the `std::reverse` line. Remove it to see the bug, then
explain the fix.

**f) "Trace this input."** The evaluator gives a new small map. Write the
table from section 1 for it, then run the program to confirm.

**g) "Allow road times with decimals."**
Change `minutes` to `double` in `Edge`, `dist` to `vector<double>`, and parse
with `stod` instead of `stoll`. Explain why INF then becomes a large double.

**h) "What if the incident is at a hospital?"**
Distance 0, route is just the junction. Test 03 already covers this.

## 5. On the day

- Bring the timestamped `Phase_I` folder exactly as is.
- Run `make test` first, so the evaluator sees 37 / 37.
- Show the benchmark table and say the one-line conclusion: *"Road maps are
  sparse, so the heap version wins by about 100× at 16,000 junctions."*
