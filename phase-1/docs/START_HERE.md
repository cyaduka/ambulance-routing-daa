# Start here

This folder is the complete Phase I version of **PBL Project 01: Smart Emergency
Ambulance Routing and Hospital Allocation**, written in C++17.

## What the program does, in one breath

A dispatcher gives it a city map (junctions joined by roads with travel times in
minutes), the junction where an emergency happened, and a list of hospitals with
their free beds. The program runs **Dijkstra's shortest-path algorithm** from the
incident, then picks the **closest hospital that still has a free bed**, and
prints the hospital, the ETA and the exact route.

## Read in this order

| # | File | Why | Time |
|---|---|---|---|
| 1 | `01_Proposal.md` | The one-page proposal: title, user, inputs, outputs, constraints | 10 min |
| 2 | `02_Design.md` | Pseudocode, why Dijkstra, why it is correct, complexity | 40 min |
| 3 | `03_Code_Walkthrough.md` | Every file and every important line explained | 60 min |
| 4 | `04_Testing_and_Results.md` | Test table and benchmark results with what they mean | 20 min |
| 5 | `05_Viva_Prep.md` | Hand trace, likely questions with answers, live-task practice | 60 min+ |

## How to build and run

Linux / Mac:
```
make
./ambulance data/sample_city.txt
./ambulance data/sample_city.txt heap
make test
make bench-run
```

Windows (MinGW or MSYS2 installed, run in its terminal):
```
mingw32-make
ambulance.exe data\sample_city.txt
run_tests.exe tests\cases
bench.exe
```

Without make, the same thing by hand:
```
g++ -std=c++17 -O2 -o ambulance src/main.cpp src/graph.cpp src/core.cpp src/dispatch.cpp
g++ -std=c++17 -O2 -o run_tests tests/run_tests.cpp src/graph.cpp src/core.cpp src/dispatch.cpp
g++ -std=c++17 -O2 -o bench src/bench.cpp src/core.cpp src/graph.cpp
```

## Before Monday, make sure you can do these without looking

1. Draw the sample city and run Dijkstra on paper (the trace is in `05_Viva_Prep.md`).
2. Explain in your own words why Dijkstra needs non-negative road times.
3. State both complexities: array O(V²), heap O((V + E) log V), and when each is better.
4. Write `dijkstraArray` from memory on a blank file. **Phase I gives 8 marks for
   writing the core algorithm live**, so practise this at least three times.
5. Run `make test` and explain any one test case.

## Rename the folder

The rules ask for a **timestamped Phase_I folder** holding exactly what you
present. Before the evaluation, copy this folder to something like
`Phase_I_2026-10-27` and do not change it afterwards.
