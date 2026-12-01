// citymap.h - everything the GUI needs to DRAW a city, on top of the Phase II
// City struct: a position and a name for every junction.
//
// The algorithms never look at positions; positions only exist so the map can
// be drawn. Road times still come from the city file.
#ifndef CITYMAP_H
#define CITYMAP_H

#include <string>
#include <vector>

#include "graph.h"

struct Pt {
    float x, y;
};

struct CityMap {
    City city;                       // the Phase II model (roads, hospitals, incident)
    std::vector<Pt> pos;             // pos[v] in 0..1 x 0..1, for drawing only
    std::vector<std::string> names;  // names[v], "J7" if the file has none
    std::string title;               // shown in the header
    std::string sourceFile;          // empty for generated cities
};

// Loads a city file with loadCity() from graph.cpp. If "<same name>.layout"
// exists next to it, junction positions and names come from there; otherwise
// a force-directed layout is computed. Returns false with `error` filled if
// the city file is invalid (the same validation as the console app).
bool loadCityMap(const std::string& path, CityMap& out, std::string& error);

// Places junctions with the Fruchterman-Reingold force-directed method:
// roads pull their two ends together, every pair of junctions pushes apart.
// O(iterations * V^2), used only for small cities without a .layout file.
void forceLayout(const City& city, std::vector<Pt>& pos);

// A random but realistic-looking city: n junctions on a jittered grid, a random
// spanning tree of streets (so everything is connected) plus extra streets,
// road minutes proportional to street length, `hospitals` hospitals.
CityMap randomGridCity(int n, int hospitals, unsigned seed);

// Shortened display name for hospital h ("Survey Chowk").
std::string hospitalName(const CityMap& m, int h);

#endif
