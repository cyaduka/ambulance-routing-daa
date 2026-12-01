// dispatch.h - turns algorithm results into the dispatcher's answer.
#ifndef DISPATCH_H
#define DISPATCH_H

#include <string>
#include <vector>

#include "graph.h"

// Follows parent[] back from `target` and returns the route src -> target.
std::vector<int> buildRoute(const std::vector<int>& parent, int target);

// Runs the chosen algorithm ("array" or "heap") on the city and returns the
// output text: either
//   HOSPITAL <junction>\nETA <minutes>\nROUTE <j1> <j2> ...\n
// or
//   NO_HOSPITAL\n
std::string runDispatch(const City& city, const std::string& algo);

#endif
