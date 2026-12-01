// dp.cpp - Bellman-Ford and Floyd-Warshall.
#include "dp.h"

#include "core.h"

void bellmanFord(const City& city, int src, std::vector<long long>& dist, std::vector<int>& parent) {
    dist.assign(city.n, INF);
    parent.assign(city.n, -1);
    dist[src] = 0;

    // After pass k, every shortest route that uses at most k roads is correct.
    // A shortest route never needs more than V-1 roads, so V-1 passes suffice.
    for (int pass = 1; pass <= city.n - 1; pass++) {
        bool changed = false;
        for (int u = 0; u < city.n; u++) {
            if (dist[u] == INF) continue;
            for (const Edge& road : city.adj[u]) {
                g_opCount++;
                if (dist[u] + road.minutes < dist[road.to]) {
                    dist[road.to] = dist[u] + road.minutes;
                    parent[road.to] = u;
                    changed = true;
                }
            }
        }
        if (!changed) break;  // nothing improved, so nothing ever will
    }
}

bool floydWarshall(const City& city, std::vector<std::vector<long long>>& d,
                   std::vector<std::vector<int>>& pred) {
    int n = city.n;
    if (n > FLOYD_MAX_JUNCTIONS) return false;

    // Base case: routes that use no intermediate junction (direct roads only).
    d.assign(n, std::vector<long long>(n, INF));
    pred.assign(n, std::vector<int>(n, -1));
    for (int i = 0; i < n; i++) d[i][i] = 0;
    for (int u = 0; u < n; u++)
        for (const Edge& road : city.adj[u])
            if (road.to != u && road.minutes < d[u][road.to]) {  // keep the faster of parallel roads
                d[u][road.to] = road.minutes;
                pred[u][road.to] = u;
            }

    // DP step: allow junction k as an intermediate stop.
    // d[i][j] = min(d[i][j], d[i][k] + d[k][j])
    for (int k = 0; k < n; k++)
        for (int i = 0; i < n; i++) {
            if (d[i][k] == INF) continue;
            for (int j = 0; j < n; j++) {
                g_opCount++;
                if (d[i][k] + d[k][j] < d[i][j]) {
                    d[i][j] = d[i][k] + d[k][j];
                    pred[i][j] = pred[k][j];
                }
            }
        }
    return true;
}
