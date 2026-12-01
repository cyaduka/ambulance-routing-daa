// core.h - the core algorithms, implemented in core.cpp.
#ifndef CORE_H
#define CORE_H

#include <climits>
#include <vector>

#include "graph.h"

// "Infinity" for unreachable junctions. Kept well below LLONG_MAX so that
// INF + a road time can never overflow.
const long long INF = LLONG_MAX / 4;

// Counts basic operations (distance checks/relaxations) so the benchmark can
// compare algorithms by work done, not just by time.
extern long long g_opCount;

// Dijkstra using a plain array scan to find the closest unvisited junction.
// After the call: dist[v] = shortest minutes from src to v (INF if unreachable),
//                 parent[v] = previous junction on that shortest route (-1 if none).
// Expected complexity: O(V^2) time, O(V) extra space.
void dijkstraArray(const City& city, int src, std::vector<long long>& dist, std::vector<int>& parent);

// Same result, but uses the MinHeap from minheap.h to find the closest junction.
// Expected complexity: O((V + E) log V) time, O(V + E) extra space.
void dijkstraHeap(const City& city, int src, std::vector<long long>& dist, std::vector<int>& parent);

// Picks the hospital to send the ambulance to, given dist[] from the incident.
// Rule: reachable, at least one free bed, smallest ETA.
//       Ties: more free beds wins, then the smaller junction number.
// Returns the index into city.hospitals, or -1 if no hospital qualifies.
int chooseHospital(const City& city, const std::vector<long long>& dist);

#endif
