// dp.h - dynamic-programming shortest paths, added in Phase II to compare
// against Dijkstra (greedy).
#ifndef DP_H
#define DP_H

#include <vector>

#include "graph.h"

// Bellman-Ford: relaxes every road up to V-1 times.
// Same output as Dijkstra (dist[] and parent[]). Stops early when a full pass
// changes nothing. Time O(V * E), extra space O(V).
void bellmanFord(const City& city, int src, std::vector<long long>& dist, std::vector<int>& parent);

// Largest city Floyd-Warshall accepts: it needs two V x V tables.
const int FLOYD_MAX_JUNCTIONS = 3000;

// Floyd-Warshall: shortest times between EVERY pair of junctions.
// d[i][j]    = shortest minutes from i to j (INF if unreachable)
// pred[i][j] = junction just before j on that route from i (-1 if none),
//              so pred[i] can be used like parent[] from Dijkstra.
// Time O(V^3), extra space O(V^2). Returns false if the city is too big.
bool floydWarshall(const City& city, std::vector<std::vector<long long>>& d,
                   std::vector<std::vector<int>>& pred);

#endif
