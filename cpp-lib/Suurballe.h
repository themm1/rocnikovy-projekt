#pragma once

#include "Graph.h"
#include "Types.h"

#include <vector>

struct TwoPathsResult {
    double score = 0.0;
    std::vector<std::string> path1, path2;
};

TwoPathsResult suurballe_two_paths(const Graph &g, int source, int target,
                                   Fraction alpha);
