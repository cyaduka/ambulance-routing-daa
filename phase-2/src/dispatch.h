// dispatch.h - turns algorithm results into the dispatcher's answer.
#ifndef DISPATCH_H
#define DISPATCH_H

#include <string>
#include <vector>

#include "graph.h"

// Shortest-path algorithms the user can pick.
//   "array"   Dijkstra with array scan      O(V^2)
//   "heap"    Dijkstra with binary heap     O((V+E) log V)
//   "bellman" Bellman-Ford                  O(V*E)
//   "floyd"   Floyd-Warshall (all pairs)    O(V^3)
bool isKnownAlgorithm(const std::string& algo);

// Fills dist[] and parent[] from src using the chosen algorithm.
// Returns false (with a reason in `error`) only if Floyd-Warshall is asked
// for a city that is too big.
bool computeRoutes(const City& city, int src, const std::string& algo, std::vector<long long>& dist,
                   std::vector<int>& parent, std::string& error);

// Follows parent[] back from `target` and returns the route src -> target.
std::vector<int> buildRoute(const std::vector<int>& parent, int target);

// Runs the chosen algorithm on the city and returns the output text: either
//   HOSPITAL <junction>\nETA <minutes>\nROUTE <j1> <j2> ...\n
// or
//   NO_HOSPITAL\n
// or
//   ERROR: <reason>\n
std::string runDispatch(const City& city, const std::string& algo);

#endif
