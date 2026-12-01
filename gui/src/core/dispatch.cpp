// dispatch.cpp - glue between the algorithms and the output.
#include "dispatch.h"

#include <algorithm>

#include "core.h"
#include "dp.h"

bool isKnownAlgorithm(const std::string& algo) {
    return algo == "array" || algo == "heap" || algo == "bellman" || algo == "floyd";
}

bool computeRoutes(const City& city, int src, const std::string& algo, std::vector<long long>& dist,
                   std::vector<int>& parent, std::string& error) {
    if (algo == "heap") {
        dijkstraHeap(city, src, dist, parent);
    } else if (algo == "bellman") {
        bellmanFord(city, src, dist, parent);
    } else if (algo == "floyd") {
        std::vector<std::vector<long long>> d;
        std::vector<std::vector<int>> pred;
        if (!floydWarshall(city, d, pred)) {
            error = "Floyd-Warshall supports at most " + std::to_string(FLOYD_MAX_JUNCTIONS) + " junctions";
            return false;
        }
        dist = d[src];  // row src = distances from the incident
        parent = pred[src];
    } else {
        dijkstraArray(city, src, dist, parent);
    }
    return true;
}

std::vector<int> buildRoute(const std::vector<int>& parent, int target) {
    std::vector<int> route;
    for (int v = target; v != -1; v = parent[v]) route.push_back(v);
    std::reverse(route.begin(), route.end());
    return route;
}

std::string runDispatch(const City& city, const std::string& algo) {
    std::vector<long long> dist;
    std::vector<int> parent;
    std::string error;
    if (!computeRoutes(city, city.incident, algo, dist, parent, error)) return "ERROR: " + error + "\n";

    int h = chooseHospital(city, dist);
    if (h < 0) return "NO_HOSPITAL\n";

    int node = city.hospitals[h].node;
    std::string out = "HOSPITAL " + std::to_string(node) + "\n";
    out += "ETA " + std::to_string(dist[node]) + "\n";
    out += "ROUTE";
    for (int v : buildRoute(parent, node)) out += " " + std::to_string(v);
    return out + "\n";
}
