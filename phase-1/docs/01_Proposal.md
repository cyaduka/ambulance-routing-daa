# Project proposal

**Title:** Smart Emergency Ambulance Routing and Hospital Allocation
**Course:** CSEG3053 Design and Analysis of Algorithms, PBL Project 01
**Language:** C++17, offline command-line product

## Target user and need

An emergency **dispatcher** at a city control room. When a call comes in, every
minute counts. The dispatcher needs to know, instantly and reliably, which
hospital the ambulance should go to and by which roads. Sending it to the nearest
hospital is not enough if that hospital has no free bed, because the patient then
has to be moved again.

## Input

1. A city map: number of junctions `V`, number of roads `E`, and for each road
   the two junctions it joins and the travel time in whole minutes.
2. A list of hospitals: the junction each one is on and its number of free beds.
3. The junction where the incident happened.

All of it comes from one plain text file (format in `README.md`), so the
evaluator can give any new input.

## Output

- The chosen hospital's junction, the ETA in minutes, and the full route, or
- `NO_HOSPITAL` when no reachable hospital has a free bed, or
- `ERROR: <reason>` when the input file is invalid.

## Constraints

- Road times are integers from 0 to 1,000,000,000 minutes. **Negative times are
  rejected**, because Dijkstra is only correct without them.
- Roads are two-way. Parallel roads and self-loops are allowed.
- 1 to 1,000,000 junctions; any number of roads and hospitals.
- The city does not have to be connected. Unreachable hospitals are ignored.

## Success criteria

- The route found is a true shortest route (checked against hand-computed cases).
- The chosen hospital always has a free bed and the smallest possible ETA.
- Every invalid file produces a clear error, never a crash.
- A city of 16,000 junctions is solved in well under a second.

## Algorithm and comparison plan

Core: **Dijkstra's algorithm** (greedy paradigm), followed by a linear scan of the
hospitals.

Comparison: two implementations of Dijkstra on the same inputs,
1. **array scan** to find the closest junction, O(V²), and
2. **binary min-heap**, O((V + E) log V),

measured by running time and operation count on sparse and dense random cities
of growing size.

## Workflow

```
 city file ──► load + validate ──► Dijkstra from incident ──► dist[], parent[]
                    │                                             │
                    ▼                                             ▼
              ERROR: reason                         choose hospital (free bed, min ETA)
                                                                  │
                                                ┌─────────────────┴───────────────┐
                                                ▼                                 ▼
                                    HOSPITAL / ETA / ROUTE                   NO_HOSPITAL
```
