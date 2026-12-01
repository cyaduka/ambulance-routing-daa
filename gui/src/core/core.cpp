// core.cpp - the core algorithms: two versions of Dijkstra and the hospital choice.
#include "core.h"

#include "minheap.h"

long long g_opCount = 0;

// Dijkstra, array version.
// Each round scans every junction to find the closest unvisited one (O(V)),
// and there are at most V rounds, so the total is O(V^2 + E) = O(V^2).
void dijkstraArray(const City& city, int src, std::vector<long long>& dist, std::vector<int>& parent) {
    dist.assign(city.n, INF);
    parent.assign(city.n, -1);
    std::vector<bool> visited(city.n, false);
    dist[src] = 0;

    for (int round = 0; round < city.n; round++) {
        // Pick the unvisited junction with the smallest known distance.
        int u = -1;
        for (int v = 0; v < city.n; v++) {
            g_opCount++;
            if (!visited[v] && (u == -1 || dist[v] < dist[u])) u = v;
        }
        // Everything left is unreachable from the incident.
        if (u == -1 || dist[u] == INF) break;

        // Greedy step: dist[u] is now final, it can never get smaller.
        visited[u] = true;

        // Relax every road out of u: is going through u a faster way to v?
        for (const Edge& road : city.adj[u]) {
            g_opCount++;
            if (dist[u] + road.minutes < dist[road.to]) {
                dist[road.to] = dist[u] + road.minutes;
                parent[road.to] = u;
            }
        }
    }
}

// Dijkstra, heap version.
// The heap gives the closest junction in O(log V) instead of an O(V) scan.
// Every successful relaxation pushes once, so at most E pushes and pops:
// O((V + E) log V) time.
void dijkstraHeap(const City& city, int src, std::vector<long long>& dist, std::vector<int>& parent) {
    dist.assign(city.n, INF);
    parent.assign(city.n, -1);
    dist[src] = 0;

    MinHeap heap;
    heap.push(0, src);

    while (!heap.empty()) {
        std::pair<long long, int> top = heap.pop();
        long long d = top.first;
        int u = top.second;
        g_opCount++;

        // Lazy deletion: u was pushed again later with a smaller distance,
        // so this older entry is out of date. Skip it.
        if (d > dist[u]) continue;

        for (const Edge& road : city.adj[u]) {
            g_opCount++;
            if (d + road.minutes < dist[road.to]) {
                dist[road.to] = d + road.minutes;
                parent[road.to] = u;
                heap.push(dist[road.to], road.to);
            }
        }
    }
}

// Linear scan over the hospitals: O(H).
int chooseHospital(const City& city, const std::vector<long long>& dist) {
    int best = -1;
    for (int i = 0; i < (int)city.hospitals.size(); i++) {
        const Hospital& h = city.hospitals[i];
        if (dist[h.node] == INF) continue;  // no road reaches it
        if (h.freeBeds <= 0) continue;      // full

        if (best == -1) {
            best = i;
            continue;
        }
        const Hospital& b = city.hospitals[best];
        bool faster = dist[h.node] < dist[b.node];
        bool sameTime = dist[h.node] == dist[b.node];
        bool moreBeds = h.freeBeds > b.freeBeds;
        bool sameBeds = h.freeBeds == b.freeBeds;
        if (faster || (sameTime && moreBeds) || (sameTime && sameBeds && h.node < b.node)) best = i;
    }
    return best;
}
