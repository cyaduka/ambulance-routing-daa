# Error analysis, limitations and reflection

## 1. Failure cases found during development

These are real problems hit while building the project, and how they were found
and fixed. They are good material for the "error analysis" part of the viva.

| # | Problem | How it showed up | Fix |
|---|---|---|---|
| 1 | **Overflow with "infinity".** Using `LLONG_MAX` as INF makes `dist[u] + w` overflow to a negative number, which then looks like a very short route. | Reasoning about the relaxation line during design. | `INF = LLONG_MAX / 4`, and Bellman-Ford / Floyd-Warshall skip relaxing from INF. |
| 2 | **Greedy-trap test was wrong at first.** Test C1 expected patient B to be stranded, but B could reach H2 *through* H1 and A in 20 minutes, under the 60-minute limit. Greedy served both, and the test failed. | `make test` reported `FAIL C1`. | The ETA table uses true shortest paths, not direct roads. Lowered the limit to 15 so the detour (20 min) is too slow. Lesson: test expectations must also use shortest paths. |
| 3 | **Writing a city file counted roads wrong.** The first version of `writeCityFile` miscounted self-loops and roads stored in both directions. | Caught in review before the stress file was generated. | Count all adjacency entries and halve; write each road once (`u <= v`). |
| 4 | **Equal routes, different paths.** With ties, Dijkstra and Floyd-Warshall can pick different (equally short) routes, so comparing routes exactly could fail even when both are correct. | Considered while adding Floyd-Warshall to the case-file tests. | Test cases use maps with unique shortest routes. Random tests compare distances and **re-walk** each route to check its length instead of comparing route text. |
| 5 | **Bellman-Ford looked faster than theory.** On random cities it was nearly as fast as heap Dijkstra. | Experiment 1. | Not a bug: the early exit stops after a few passes. Added Experiment 4 (chain city) to show the true O(V·E) worst case. |
| 6 | **Floyd-Warshall memory.** Two V×V tables for 50,000 junctions would need about 30 GB. | Planning the stress scenario. | Limited to 3,000 junctions with a clear message; the compare option skips it on bigger cities. |

## 2. Limitations of the product

1. **Static travel times.** Road times are fixed numbers from the file. Real
   traffic changes during the trip, and the route is not recalculated.
2. **Bed counts are a local snapshot.** If two dispatchers use separate copies
   of the program, both could count the same last bed. A shared database would
   be needed.
3. **No severity or speciality.** A burn or cardiac case may need a particular
   hospital, not just the nearest bed. Each patient is treated the same.
4. **Ambulance location not modelled.** The route is incident → hospital. The
   trip from the ambulance's base to the incident is not included, and there is
   no limit on the number of ambulances.
5. **Matching maximises count, not total time.** Among all plans serving the
   most patients, it does not guarantee the smallest total ETA (it only tries
   nearer hospitals first). Min-cost flow would fix this.
6. **Allocation is offline.** All patients in the batch are known up front. In
   reality calls arrive one by one; deciding without knowing future calls is an
   *online* problem, where no method can always match the offline optimum.
7. **Whole minutes, two-way roads.** No one-way streets or seconds. One-way
   roads are a one-line change (see `07_Viva_Prep.md`).
8. **Floyd-Warshall memory.** Limited to 3,000 junctions.
9. **Junctions are numbers.** Names appear only as comments in the sample file.

## 3. Ethical and safety notes

- A wrong route in a real ambulance system can cost a life, which is why every
  algorithm is cross-checked against the others and against brute force.
- The allocation rule decides who is *not* served when beds run out. This
  product maximises the number of patients served, but a real system must also
  consider medical urgency, and a human dispatcher must be able to override it.
- The sample city uses made-up travel times. Results should never be taken as
  real advice for Dehradun.

## 4. Possible improvements

| Improvement | Algorithm idea |
|---|---|
| Live traffic | Rerun heap Dijkstra when a road time changes (fast enough: 75 ms at 100,000 junctions), or use A* with a distance estimate |
| Lowest total time for the maximum number of patients | Min-cost max-flow |
| Severity | Weighted matching: urgent patients count more |
| Choose which ambulance to send | Second matching (ambulances ↔ incidents) before the hospital matching |
| Faster all-pairs on sparse maps | Run heap Dijkstra from every junction: O(V (V+E) log V) instead of O(V³) |
| One ambulance, several pickups | TSP-style; NP-hard, so use a DP for small groups (Held-Karp) or a heuristic |

## 5. Reflection

- **Simple first, then measure.** The array version of Dijkstra was the easiest
  to get right and trace by hand. Having it as a reference made it safe to add
  the heap version, Bellman-Ford and Floyd-Warshall, because every new algorithm
  had to match it on hundreds of random maps.
- **Theory predicted the experiments well.** The measured growth (4× for V²,
  8× for V³, about 2× for (V+E) log V) matched the complexity analysis. The one
  surprise, Bellman-Ford's speed on random maps, was explained by the early exit
  and confirmed with an adversarial input.
- **Greedy is not always enough.** Dijkstra's greedy choice is provably optimal
  for one patient, but the same "take the nearest" idea fails for many patients
  sharing beds. That needed a different paradigm (augmenting paths).
- **Brute force is a great tester.** It is useless as a product (exponential)
  but perfect for checking an optimised algorithm on small inputs.
