// allocation.h - Phase II: several patients at once, limited beds.
//
// Problem: given incidents (one patient each), hospitals with free beds and a
// time limit T (the "golden hour"), send as many patients as possible to a
// hospital they can reach within T, never exceeding any hospital's beds.
#ifndef ALLOCATION_H
#define ALLOCATION_H

#include <vector>

#include "graph.h"

struct Assignment {
    int incident;   // junction of the patient
    int hospital;   // index into city.hospitals, or -1 if not served
    long long eta;  // minutes (only meaningful when hospital != -1)
};

struct AllocationResult {
    std::vector<Assignment> rows;  // same order as the incidents given
    int served = 0;
    long long totalEta = 0;        // sum over served patients
};

// eta[i][h] = shortest minutes from incident i to hospital h (INF if unreachable).
// Runs heap Dijkstra once per incident: O(I * (V + E) log V).
std::vector<std::vector<long long>> buildEtaTable(const City& city, const std::vector<int>& incidents);

// GREEDY: patients in arrival order, each takes the nearest hospital that
// still has a bed and is within the limit. O(I * H). Fast but can strand
// patients that a smarter plan would have served.
AllocationResult greedyAllocate(const City& city, const std::vector<int>& incidents,
                                const std::vector<std::vector<long long>>& eta, long long limit);

// MAXIMUM BIPARTITE MATCHING (augmenting paths, hospitals with capacities):
// serves the largest possible number of patients within the limit.
// O(I^2 * H) in the worst case.
AllocationResult matchingAllocate(const City& city, const std::vector<int>& incidents,
                                  const std::vector<std::vector<long long>>& eta, long long limit);

#endif
