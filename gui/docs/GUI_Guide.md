# GUI Guide: how it works, how to demo it, what to say

## 1. The idea in one paragraph

The algorithms did not change. `src/core/` is the same Phase II code (Dijkstra with
an array and with the hand-written min-heap, Bellman-Ford, Floyd-Warshall, the
hospital rule, greedy and matching allocation). The GUI is a layer on top. It
calls those functions, stores what they return (`dist[]`, `parent[]`, the chosen
hospital, the allocation rows, timings and operation counts) and draws them. If an
examiner asks "is the GUI doing its own routing?", the answer is no.
`app.cpp` is the only file that calls the algorithms, and every call is a Phase II
function.

## 2. Architecture

```
main_win.cpp   window, frame loop (~60 fps), mouse + keyboard, PNG screenshots
     |
     v
app.cpp        state + logic: startDispatch(), runAllocation(), startRace(), startScaling()
     |              calls ->  computeRoutes(), chooseHospital(), buildRoute()      (dispatch.cpp, core.cpp)
     |                        buildEtaTable(), greedyAllocate(), matchingAllocate() (allocation.cpp)
     |                        randomCity()                                          (benchmark.cpp)
     v
draw.cpp       draws the state every frame; buttons report clicks (immediate-mode UI)
canvas.h       rectangles, lines, circles, text: thin wrapper over GDI+ and GDI
citymap.cpp    where each junction is drawn (.layout file, or force-directed layout)
```

**Why Win32 + GDI+ and not Qt or SFML?** They come with Windows. There is nothing
to install, the build is one `g++` line, and the `.exe` runs on any Windows laptop.
Qt or SFML would add hundreds of MB and setup steps that can fail on exam day.

**Immediate-mode UI.** Every frame the whole window is redrawn from the state.
A function like `button(x, y, w, h, "Dispatch")` draws the button and returns true
if it was clicked this frame. Nothing is kept per widget, so the screen can never
fall out of sync with the data.

**Double buffering.** Each frame is drawn into an off-screen bitmap and copied to
the window in one `BitBlt`, so it never flickers.

**Scaling.** The design is 900 logical pixels tall and every coordinate is
multiplied by `scale = windowHeight / 900`. The layout looks the same on a
1366×768 laptop and on a 1080p projector.

## 3. What each tab shows, and which code produces it

### Live Dispatch
1. `startDispatch()` calls `computeRoutes(city, incident, algo, dist, parent)`
   once and records `g_opCount`, which gives the "basic operations" number. Then it
   runs again for about 15 ms to get an average run time in microseconds.
2. `chooseHospital(city, dist)` picks the hospital. `buildRoute(parent, node)`
   gives the route.
3. **The animation shows facts that are already computed.** Junctions are coloured in increasing
   `dist[]` order, which is exactly the order Dijkstra finalises them (its greedy
   choice). The blue edges are `parent[v] → v`, the shortest-path tree.
   For Bellman-Ford and Floyd-Warshall the same tree is shown as their final result.
4. Step 2 rings the hospitals. Green is chosen, amber is a reachable candidate, red is full, grey is
   unreachable.
5. Step 3: the ambulance's position follows the route's cumulative minutes, so it
   spends longer on slower roads.
6. With "Arriving patient takes a bed" ticked, arrival does `freeBeds--`. Dispatch
   again from the same place and you will see the hospital fill up and the
   route move to the next one. This is a live capacity shock.

### Many Patients
`runAllocation()` builds the ETA table (one heap Dijkstra per patient), then runs
`greedyAllocate()` and `matchingAllocate()` with the golden-hour limit from the
slider. Both use the beds as loaded from the file. Each curve is one patient going to
one hospital, and a grey patient with a red ✗ is not served.

### Algorithm Race
`startRace()` runs on a background thread so the window keeps animating. It makes
one `randomCity(V, E)` and times each algorithm from junction 0, repeating
until about 30 ms have been spent so tiny times are stable. It then checks that all
`dist[]` arrays are identical. The ambulances' speeds are proportional to the
measured times. Floyd-Warshall is skipped above 700 junctions, because V³ steps
would freeze the demo.

The scaling chart measures V = 100 … 3,200 and prints the slope between the last
two sizes: `log(t2/t1) / log(V2/V1)`. On sparse cities you should see about V^2 for
array Dijkstra, about V^1 for heap Dijkstra and about V^3 for Floyd-Warshall. That
is the complexity analysis, measured.

## 4. A 3-minute demo script for the evaluation

1. **Open on Live Dispatch.** "This is Dehradun: 15 junctions, 24 roads, 5 hospitals with free beds."
2. Click **Ballupur**, keep **Dijkstra (heap)**, press **Dispatch**. "Blue means
   settled. Dijkstra always finalises the closest unsettled junction. Then we pick the
   nearest hospital with a bed: Survey Chowk, 11 minutes, via Clock Tower."
3. Open the **Distance table**. "This is dist[] and parent[]. The route comes from
   following parent[] back."
4. Press **–** on Survey Chowk until it says FULL, then dispatch again. "Same
   emergency, but now it goes somewhere else. This is the capacity-shock case."
5. Switch to **Floyd-Warshall** and dispatch. "Same answer, different paradigm (DP). Look at
   the operation count: V³."
6. **Many Patients** tab: "Rush hour, 8 patients, 15-minute limit. Greedy serves 5,
   matching serves 8. Greedy's first patients take beds the later ones needed.
   Augmenting paths move them." Drag the slider to show how the limit changes it.
7. **Algorithm Race** tab: set 1,500 junctions and press Start. "All four agree on
   every distance. Heap is about 20× faster than the array version." Press **Run scaling test**.
   "The measured slopes match the Big-O."
8. **Open file…** and pick `bad_city_example.txt`. "Bad input is rejected with a
   clear message, using the same validation as the console version."

## 5. Viva questions about the GUI

**Q. Did you change the algorithms for the GUI?**
No. `src/core` is identical to Phase II. The GUI only calls `computeRoutes`,
`chooseHospital`, `buildRoute`, `buildEtaTable`, `greedyAllocate`,
`matchingAllocate` and `randomCity`.

**Q. How does the animation know the order Dijkstra visited junctions?**
Dijkstra settles junctions in non-decreasing order of their final distance. That is
its greedy property. Sorting reachable junctions by `dist[]` reproduces the
order without changing `core.cpp`. Junctions with equal distances can appear in
either order, and that does not change any result.

**Q. Where do the map positions come from?**
They come from `dehradun_city.layout`: x, y and a name per junction. Positions are only for
drawing, and the algorithms use minutes from the city file. For a file without a layout,
`forceLayout()` (Fruchterman-Reingold) places junctions. Roads act like springs,
every pair of junctions pushes apart, and it cools down for 300 rounds:
O(iterations · V²).

**Q. How is the random city generated?**
Junctions go on a jittered grid. A random spanning tree (Kruskal with union-find on
shuffled candidate streets) makes it connected, then 45% of the remaining streets
are added. Minutes are proportional to street length.

**Q. Why does the race run in a thread?**
Timing 3,000-junction cities takes a moment, and the window must keep repainting.
The worker writes its results and then sets an atomic flag. The drawing code reads them
after seeing the flag.

**Q. Why is Bellman-Ford sometimes almost as fast as heap Dijkstra here?**
It stops early when a full pass changes nothing. On random cities the shortest
paths use only a few roads, so it needs only a few passes. The adversarial chain
city in Phase II (`results/adversarial.csv`) forces its O(V·E) worst case.

**Q. What happens with a 50,000-junction city?**
Loading and dispatch still work. The map says it is too big to draw and the result
is shown in the panel. Drawing is limited to 400 junctions, and Floyd-Warshall to its 3,000 cap.

## 6. Screenshots

`screenshots/` holds nine 1920×1080 images generated by the program itself
(`AmbulanceGUI.exe --shot <scene> <file.png> 1920 1080`, or `make screenshots`):
search in progress, ambulance driving, arrival, capacity shock, random city,
greedy vs matching, the algorithm race, how it works, and a rejected file.
