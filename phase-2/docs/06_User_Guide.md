# User guide

Start the program with `./ambulance` (Windows: `ambulance.exe`) from the
`Phase_II` folder. Every question checks your answer: if you type letters where a
number is needed, or a number out of range, it asks again. Where you see
`[Enter = ...]`, pressing Enter uses that default.

![Input validation](../screenshots/06_validation.png)

## The menu

```
==================== AMBULANCE DISPATCH SYSTEM ====================
City: none loaded
  1. Load city file
  2. Show city and hospital beds
  3. Dispatch one incident
  4. Allocate many patients (greedy vs matching)
  5. Compare all shortest-path algorithms
  6. Update hospital beds
  7. Generate a random city
  8. Run benchmark experiments
  9. Export last result to CSV
  0. Exit
```

### 1. Load city file
Type a path such as `data/scenarios/dehradun_city.txt`. If the file is wrong,
the exact problem is shown (for example `road 3 has negative travel time`) and
the previous city stays loaded.

### 2. Show city and hospital beds
Lists every hospital with its junction and free beds. Full ones are marked `(FULL)`.

![Load and show](../screenshots/01_load_and_show.png)

### 3. Dispatch one incident
1. Junction of the emergency (Enter = the file's default).
2. Algorithm 1-4 (Enter = heap Dijkstra).
3. Shows the hospital, ETA, route, time taken and operation count.
4. Asks whether to admit the patient. `y` uses one bed, so the next dispatch
   sees the new count.

If no hospital fits, it says why: no hospitals, none reachable, or all full.

![Dispatch](../screenshots/02_dispatch.png)
![Capacity shock](../screenshots/03_capacity_shock.png)

### 4. Allocate many patients
1. Read patients from a file (for example `data/scenarios/incidents_rush_hour.txt`)
   or type their junctions.
2. Time limit in minutes (Enter = 60, `-1` = no limit).
3. Shows each patient's hospital and ETA under greedy and under maximum
   matching, with totals.
4. Optionally applies the matching plan to the bed counts.

Incident file format:
```
8                  # number of patients
5 1 4 4 0 1 11 1   # junction of each, in arrival order
```

![Allocation](../screenshots/04_allocation.png)

### 5. Compare all shortest-path algorithms
Runs all four from the city's default incident, shows time, operations and the
best ETA, and checks every algorithm finds the same shortest time to every
junction. Algorithms that would take too long on a huge city are skipped.

![Compare on stress city](../screenshots/05_compare_stress.png)

### 6. Update hospital beds
Choose a hospital by its `#` and type the new number of free beds. Use this to
simulate a hospital filling up (capacity shock) or beds being freed.

### 7. Generate a random city
Asks for junctions, average roads per junction, hospitals, a seed and a file
name. Same seed = same city. Can load it straight away. This is how
`data/scenarios/stress_50000.txt` was made (50,000 junctions, 4 roads per
junction, 40 hospitals, seed 2026).

### 8. Run benchmark experiments
Quick (seconds) or full (about 15 seconds). Prints tables and writes four CSV
files into the folder you name (it must exist).

### 9. Export last result to CSV
Saves the result of the last option 3, 4 or 5 to a CSV file you can open in Excel.

## One-shot command (Phase I style)

```
./ambulance data/scenarios/dehradun_city.txt heap
HOSPITAL 11
ETA 7
ROUTE 1 11
```
Algorithms: `array`, `heap`, `bellman`, `floyd`.

## City file format

```
15 24        # junctions (0..14) and roads
0 5 4        # one line per road: from to minutes (two-way, 0 or more)
...
5            # number of hospitals
5 4          # junction  free-beds
...
1            # incident junction
```
Anything after `#` is a comment.

## Files in `data/scenarios`

| File | What it is |
|---|---|
| `dehradun_city.txt` | 15 junctions named after Dehradun areas (made-up times), 5 hospitals |
| `capacity_shock.txt` | Same city, Survey Chowk hospital full, Jogiwala down to 1 bed, incident at Clock Tower |
| `incidents_rush_hour.txt` | 8 patients for option 4 (use limit 15) |
| `stress_50000.txt` | 50,000 junctions, 100,000 roads, 40 hospitals |
