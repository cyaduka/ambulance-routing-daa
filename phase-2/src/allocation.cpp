// allocation.cpp - greedy vs maximum-matching allocation of many patients.
#include "allocation.h"

#include <algorithm>

#include "core.h"

std::vector<std::vector<long long>> buildEtaTable(const City& city, const std::vector<int>& incidents) {
    std::vector<std::vector<long long>> eta(incidents.size(), std::vector<long long>(city.hospitals.size()));
    std::vector<long long> dist;
    std::vector<int> parent;
    for (size_t i = 0; i < incidents.size(); i++) {
        dijkstraHeap(city, incidents[i], dist, parent);
        for (size_t h = 0; h < city.hospitals.size(); h++) eta[i][h] = dist[city.hospitals[h].node];
    }
    return eta;
}

// Fills served / totalEta from the rows.
static void summarise(AllocationResult& r) {
    r.served = 0;
    r.totalEta = 0;
    for (const Assignment& a : r.rows)
        if (a.hospital != -1) {
            r.served++;
            r.totalEta += a.eta;
        }
}

AllocationResult greedyAllocate(const City& city, const std::vector<int>& incidents,
                                const std::vector<std::vector<long long>>& eta, long long limit) {
    std::vector<int> bedsLeft;
    for (const Hospital& h : city.hospitals) bedsLeft.push_back(h.freeBeds);

    AllocationResult r;
    for (size_t i = 0; i < incidents.size(); i++) {
        // Same rule as chooseHospital: smallest ETA, then more beds, then smaller junction.
        int best = -1;
        for (int h = 0; h < (int)city.hospitals.size(); h++) {
            g_opCount++;
            if (bedsLeft[h] <= 0 || eta[i][h] > limit) continue;
            if (best == -1 || eta[i][h] < eta[i][best] ||
                (eta[i][h] == eta[i][best] && (bedsLeft[h] > bedsLeft[best] ||
                                               (bedsLeft[h] == bedsLeft[best] &&
                                                city.hospitals[h].node < city.hospitals[best].node))))
                best = h;
        }
        if (best != -1) bedsLeft[best]--;  // the greedy choice is never undone
        r.rows.push_back({incidents[i], best, best == -1 ? 0 : eta[i][best]});
    }
    summarise(r);
    return r;
}

namespace {

// State for the augmenting-path search.
struct Matcher {
    const std::vector<std::vector<long long>>& eta;
    std::vector<std::vector<int>> options;   // options[i] = hospitals patient i can reach in time, nearest first
    std::vector<int> capacity;               // free beds per hospital
    std::vector<std::vector<int>> patients;  // patients[h] = patients currently placed at hospital h
    std::vector<int> placedAt;               // placedAt[i] = hospital of patient i, or -1

    // Tries to give patient i a bed. If every reachable hospital is full, it tries
    // to move one of that hospital's patients somewhere else to make room.
    // seen[] stops the search visiting a hospital twice in one attempt.
    bool tryPlace(int i, std::vector<bool>& seen) {
        for (int h : options[i]) {
            if (seen[h]) continue;
            seen[h] = true;
            g_opCount++;

            if ((int)patients[h].size() < capacity[h]) {  // free bed
                patients[h].push_back(i);
                placedAt[i] = h;
                return true;
            }
            for (int& j : patients[h]) {  // full: can someone here move elsewhere?
                if (tryPlace(j, seen)) {  // j now has a bed at another hospital
                    j = i;                // so i takes j's bed here
                    placedAt[i] = h;
                    return true;
                }
            }
        }
        return false;
    }
};

}  // namespace

AllocationResult matchingAllocate(const City& city, const std::vector<int>& incidents,
                                  const std::vector<std::vector<long long>>& eta, long long limit) {
    int I = (int)incidents.size(), H = (int)city.hospitals.size();
    Matcher m{eta, std::vector<std::vector<int>>(I), {}, std::vector<std::vector<int>>(H), std::vector<int>(I, -1)};
    for (const Hospital& h : city.hospitals) m.capacity.push_back(h.freeBeds);

    // Edges of the bipartite graph: patient i -- hospital h when reachable in time.
    // Trying nearer hospitals first keeps ETAs low (it does not change the count).
    for (int i = 0; i < I; i++) {
        for (int h = 0; h < H; h++)
            if (eta[i][h] <= limit && m.capacity[h] > 0) m.options[i].push_back(h);
        std::sort(m.options[i].begin(), m.options[i].end(),
                  [&](int a, int b) { return eta[i][a] != eta[i][b] ? eta[i][a] < eta[i][b] : a < b; });
    }

    // One augmenting-path search per patient (Berge: the result is maximum).
    for (int i = 0; i < I; i++) {
        std::vector<bool> seen(H, false);
        m.tryPlace(i, seen);
    }

    AllocationResult r;
    for (int i = 0; i < I; i++) {
        int h = m.placedAt[i];
        r.rows.push_back({incidents[i], h, h == -1 ? 0 : eta[i][h]});
    }
    summarise(r);
    return r;
}
