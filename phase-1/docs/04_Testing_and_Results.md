# Testing and results

Raw output is saved in `results/test_results.txt` and `results/benchmark.csv`.
Machine used: Intel Xeon 2.8 GHz, 4 cores, g++ 13.3 with `-O2`. Your laptop's
times will differ, but the pattern will be the same.

## Test cases

Every case runs with **both** algorithms, so 18 files × 2 + 1 missing-file check
= **37 checks. All 37 pass.**

The "sample city" used in several cases (junction letters A=0, B=1, C=2, D=3, E=4):
```
A-B 4   A-C 2   C-B 1   B-D 5   C-D 8   D-E 3   C-E 10
```

| # | Type | Input | Expected | Actual |
|---|---|---|---|---|
| 01 | Normal | Sample city, D full, E has 2 beds, incident A | E, ETA 11, route 0 2 1 3 4 | Same ✅ |
| 02 | Normal | Sample city, D has 1 bed | D, ETA 8, route 0 2 1 3 | Same ✅ |
| 03 | Boundary | One junction, hospital on it | Junction 0, ETA 0, route 0 | Same ✅ |
| 04 | Boundary | Hospital on a junction no road reaches | NO_HOSPITAL | Same ✅ |
| 05 | Boundary | Every hospital has 0 beds | NO_HOSPITAL | Same ✅ |
| 06 | Boundary | Zero hospitals | NO_HOSPITAL | Same ✅ |
| 07 | Boundary | A road that takes 0 minutes | ETA 0, route 0 1 | Same ✅ |
| 08 | Boundary | Two hospitals at equal ETA, 1 vs 3 beds | The one with 3 beds | Same ✅ |
| 09 | Boundary | Equal ETA and equal beds | Smaller junction number | Same ✅ |
| 10 | Adversarial | Direct road 10 min vs 3-road detour of 3 min | ETA 3 via 0 1 2 3 | Same ✅ |
| 11 | Adversarial | Two parallel roads (7 and 3) plus a self-loop | ETA 3 | Same ✅ |
| 12 | Invalid | Road with −4 minutes | ERROR: negative travel time | Same ✅ |
| 13 | Invalid | Road to junction 5 in a 2-junction city | ERROR: junction outside 0..1 | Same ✅ |
| 14 | Invalid | The word `one` instead of a number | ERROR: line 2: not a number | Same ✅ |
| 15 | Invalid | File stops before the hospital list ends | ERROR: file ended early | Same ✅ |
| 16 | Invalid | Incident at junction 9 that doesn't exist | ERROR: incident does not exist | Same ✅ |
| 17 | Invalid | Zero junctions | ERROR: must be between 1 and 1000000 | Same ✅ |
| 18 | Invalid | Extra number after the incident | ERROR: extra numbers | Same ✅ |
| 19 | Invalid | File does not exist | ERROR: cannot open file | Same ✅ |

Why case 10 matters: a naive "take the direct road" or "go to whichever
hospital looks closest" approach answers 10 minutes. Dijkstra correctly finds 3.

Why case 01 matters: hospital D is closer (8 min) but full, so the program must
skip it and choose E (11 min). It tests the allocation logic, not just routing.

## Stress test and empirical comparison

Average of 3 runs on the same random city for both versions. Operation count =
scan steps + relaxations (array) or heap pops + relaxations (heap).

### Sparse cities (E = 4V, like real road networks)

| Junctions V | Roads E | Array ms | Heap ms | Array ops | Heap ops | Heap speed-up |
|---|---|---|---|---|---|---|
| 500 | 2,000 | 0.48 | 0.07 | 254,000 | 4,893 | ~7× |
| 1,000 | 4,000 | 1.70 | 0.15 | 1,008,000 | 9,691 | ~11× |
| 2,000 | 8,000 | 7.58 | 0.36 | 4,016,000 | 19,446 | ~21× |
| 4,000 | 16,000 | 40.79 | 1.01 | 16,032,000 | 38,875 | ~40× |
| 8,000 | 32,000 | 201.81 | 2.34 | 64,064,000 | 77,680 | ~86× |
| 16,000 | 64,000 | 866.02 | 8.25 | 256,128,000 | 155,334 | ~105× |

**What it shows:** every time V doubles, the array version's operations go up
about **4×** (256k → 1M → 4M → 16M → 64M → 256M). That is the V² growth. The
heap version's operations only about **double**, which matches
(V + E) log V growing only a little faster than linear.

### Dense cities (E ≈ V²/8)

| Junctions V | Roads E | Array ms | Heap ms | Array ops | Heap ops |
|---|---|---|---|---|---|
| 250 | 7,781 | 0.15 | 0.09 | 78,062 | 16,319 |
| 500 | 31,187 | 0.56 | 0.21 | 312,374 | 64,037 |
| 1,000 | 124,875 | 2.43 | 0.97 | 1,249,750 | 253,191 |
| 2,000 | 499,750 | 12.88 | 4.13 | 4,999,500 | 1,006,777 |

**What it shows:** the gap shrinks from ~105× to ~3×. In dense cities E is close
to V², so the heap's advantage mostly disappears, just as the theory predicts.
The heap is still a little faster here because only *successful* relaxations
push onto the heap, and in practice far fewer than E succeed. With a complete
graph (every junction joined to every other) the array version would catch up
or win.

### Conclusion

Real road maps are sparse, so the **heap version is the right choice for the
product**. The array version is simpler, has smaller memory use (O(V) vs
O(V + E)), and is competitive only on very dense graphs.

## Limitations (honest list)

1. **Static traffic.** Road times are fixed numbers. Real traffic changes
   during the trip; the route is not updated.
2. **One incident, one ambulance.** It doesn't plan several emergencies at once
   or decide which ambulance to send. (Planned for Phase II: matching.)
3. **Bed counts are a snapshot.** If two dispatchers choose the same hospital
   at the same moment, both may count the same last bed.
4. **Whole minutes only.** No seconds or fractional times.
5. **Severity ignored.** A trauma case may need a specific hospital type,
   not just the nearest bed.
6. **Ambulance base not modelled.** We route incident → hospital only. The
   ambulance's trip from its base to the incident isn't modelled yet.
7. **Memory.** The adjacency list uses O(V + E). A national map with hundreds of
   millions of roads would need a smarter format.
