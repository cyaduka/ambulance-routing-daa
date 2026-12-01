// dispatch.cpp - glue between the algorithms and the output.
#include "dispatch.h"

#include <algorithm>

#include "core.h"

std::vector<int> buildRoute(const std::vector<int>& parent, int target) {
    std::vector<int> route;
    for (int v = target; v != -1; v = parent[v]) route.push_back(v);
    std::reverse(route.begin(), route.end());
    return route;
}

std::string runDispatch(const City& city, const std::string& algo) {
    std::vector<long long> dist;
    std::vector<int> parent;
    if (algo == "heap")
        dijkstraHeap(city, city.incident, dist, parent);
    else
        dijkstraArray(city, city.incident, dist, parent);

    int h = chooseHospital(city, dist);
    if (h < 0) return "NO_HOSPITAL\n";

    int node = city.hospitals[h].node;
    std::string out = "HOSPITAL " + std::to_string(node) + "\n";
    out += "ETA " + std::to_string(dist[node]) + "\n";
    out += "ROUTE";
    for (int v : buildRoute(parent, node)) out += " " + std::to_string(v);
    return out + "\n";
}
