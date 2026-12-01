# Smart Ambulance Dispatch: GUI edition

CSEG3053 DAA, PBL Project 01. A Windows desktop app in C++17 on top of the Phase II
algorithms. The map is drawn live, the ambulance drives the route, and all four
shortest-path algorithms can be raced against each other.

**To run it:** double-click `AmbulanceGUI.exe` (keep the `data` folder next to it).

## Build it yourself

You only need MinGW-w64 `g++`, from MSYS2, w64devkit or the MinGW that comes with
Code::Blocks. The program uses the Win32 API and GDI+, which come with every copy of
Windows, so there is nothing else to download.

```
build.bat                (or: mingw32-make)
AmbulanceGUI.exe
```

The one-line version, if you prefer to type it:

```
g++ -std=c++17 -O2 -Isrc/core -Isrc/gui -o AmbulanceGUI.exe src/gui/main_win.cpp src/gui/draw.cpp src/gui/app.cpp src/gui/citymap.cpp src/core/graph.cpp src/core/core.cpp src/core/dp.cpp src/core/dispatch.cpp src/core/allocation.cpp src/core/benchmark.cpp -mwindows -lgdiplus -lgdi32 -lcomdlg32 -static
```

## What is on screen

| Tab | What it shows |
|---|---|
| **Live Dispatch** | Dehradun map. Click a junction to place the emergency, pick an algorithm and press Dispatch. Junctions turn blue in the order Dijkstra settles them, then the hospitals are checked, then the ambulance drives the route while the ETA counts down. Use + / – to fill or free beds, and the route changes. A distance table shows dist[] and parent[]. |
| **Many Patients** | Greedy vs maximum bipartite matching side by side, with a golden-hour slider. Rush hour gives greedy 5 of 8 and matching 8 of 8. Click the map to add patients. |
| **Algorithm Race** | All four algorithms on the same random city (100 to 3,000 junctions, sparse or dense). They are timed live, the program checks that their answers are identical, and a log-scale chart shows how run time grows. |
| **How It Works** | Pipeline from file to route, key ideas, headline numbers. |

Keys: `1`-`4` switch tabs, `Space` dispatches (or skips the animation), `R` makes a new random city.

## Folder layout

| Path | Contents |
|---|---|
| `src/core/` | The Phase II algorithm files, **byte-for-byte unchanged** |
| `src/gui/canvas.h` | Drawing helper (GDI+ shapes, GDI text, scaling) |
| `src/gui/citymap.*` | Junction positions and names, force-directed layout, random city generator |
| `src/gui/app.*` | GUI state and every call into the algorithms |
| `src/gui/draw.cpp` | The four screens, buttons, map and charts |
| `src/gui/main_win.cpp` | Window, 60 fps frame loop, mouse/keys, `--shot` screenshot mode |
| `data/scenarios/` | City files plus `.layout` files with map positions and names |
| `screenshots/` | Nine screenshots of the app, made by the app itself |
| `docs/GUI_Guide.md` | How the GUI works, demo script for the evaluation, viva questions |
