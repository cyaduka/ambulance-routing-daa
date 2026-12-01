// graph.h - city road network model for the ambulance routing system.
#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <vector>

// One road leaving a junction: where it goes and how many minutes it takes.
struct Edge {
    int to;
    int minutes;
};

// A hospital sits on a junction and has some number of free beds.
struct Hospital {
    int node;
    int freeBeds;
};

// The whole city: junctions 0..n-1, two-way roads stored as an adjacency list.
struct City {
    int n = 0;                           // number of junctions
    std::vector<std::vector<Edge>> adj;  // adj[u] = roads leaving junction u
    std::vector<Hospital> hospitals;
    int incident = -1;                   // junction where the emergency is
};

// Reads a city file (format described in README.md).
// Returns true on success. On failure returns false and fills `error`.
bool loadCity(const std::string& path, City& city, std::string& error);

// Reads a list of incidents for multi-patient allocation:
//   k            number of incidents
//   j1 j2 ...    the junction of each one (in arrival order)
// Every junction must exist in a city of n junctions.
bool loadIncidents(const std::string& path, int n, std::vector<int>& incidents, std::string& error);

#endif
