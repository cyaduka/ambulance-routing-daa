# Changes since Phase I

Phase I delivered the core: one incident, Dijkstra (array and heap), hospital
choice with free beds, 19 test cases and a timing comparison. Phase II turns it
into a complete product and widens the analysis.

| Area | Phase I | Phase II |
|---|---|---|
| Interface | One command: `ambulance <file> [array\|heap]` | Menu-driven app with 9 options, every input validated, plus the old command still works |
| Shortest-path algorithms | 2 (both Dijkstra) | 4: + Bellman-Ford and Floyd-Warshall (dynamic programming) |
| Paradigms | Greedy | Greedy, dynamic programming, bipartite matching |
| Patients | One at a time | Many at once with scarce beds: greedy vs maximum matching |
| Bed tracking | Read from file only | Admit a patient (bed used), update beds, apply an allocation plan |
| Scenarios | Small test cities | Named sample city, capacity shock, rush hour, 50,000-junction stress city, random city generator |
| Tests | 19 cases × 2 algorithms = 37 checks | 96 checks: case files × 4 algorithms, incident-file checks, allocation cases, 300 random cross-checks, 500 brute-force oracle checks, 100,000-junction stress |
| Experiments | 1 (array vs heap) | 4: all algorithms on sparse and dense maps, many-queries crossover, allocation quality, adversarial worst case |
| Evidence | CSV table | CSV files, 4 charts, 6 screenshots, demo transcripts |
| Output | Screen only | Export any result to CSV |
| Docs | Proposal, design, walkthrough, results, viva | + limitations and reflection, user guide, declaration |

## Response to likely Phase I feedback

| Possible feedback | What was done |
|---|---|
| "Only one paradigm (greedy)." | Added Bellman-Ford and Floyd-Warshall (DP) and maximum bipartite matching, each compared against the greedy method. |
| "Show when your algorithm choice matters." | Experiment 2 finds the point where Floyd-Warshall becomes worth it (~3,700 queries at V=500). Experiment 3 shows greedy allocation stranding patients. |
| "Need stronger evidence of correctness." | Added a brute-force oracle for allocation (500 random cases) and cross-checks of all four algorithms on 300 random cities, including disconnected maps, zero-minute roads and self-loops. Every reported route is re-walked and its length checked. |
| "No real product yet." | Menu app with validation, beds that change as patients are admitted, CSV export and a random city generator. |
| "Worst-case behaviour not shown." | Experiment 4 builds a chain city that forces Bellman-Ford to use all V−1 passes. |

## What stayed the same

`core.cpp` (Dijkstra and hospital choice), `minheap.h` and the city file format
are unchanged, so every Phase I test still passes, now with all four algorithms.
