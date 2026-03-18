#pragma once

#include "Graph.h"
#include "Types.h"

#include <string>
#include <vector>

bool is_valid_path(const Graph &g, const std::vector<int> &path);

double score_two_paths(const Graph &g, const std::vector<int> &p1,
                       const std::vector<int> &p2, Fraction alpha);

std::vector<int> get_freq_table(const Graph &g,
                                const std::vector<std::string> &path1,
                                const std::vector<std::string> &path2);

std::vector<int> map_names_to_ids(const Graph &g,
                                  const std::vector<std::string> &names);
