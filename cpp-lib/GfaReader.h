#pragma once

#include "Graph.h"

#include <istream>
#include <optional>
#include <string>
#include <vector>

struct GfaReadOptions {
    int default_score = 1;
    bool require_positive_orientation = true;
    bool parse_expected_paths_from_W = true;
    std::optional<std::string> expected_walk_sample_id;
};

struct GfaReadResult {
    Graph graph;
    std::vector<std::string> path1, path2;
};

GfaReadResult read_gfa(std::istream &in, const GfaReadOptions &opt);
