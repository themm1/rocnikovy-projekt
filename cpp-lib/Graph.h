#pragma once

#include <iosfwd>
#include <string>
#include <unordered_map>
#include <vector>

struct Graph {
    std::vector<std::vector<int>> edges;
    std::vector<int> scores;
    std::vector<std::string> names, sequences;
    std::unordered_map<std::string, int> id_of;

    int add_vertex(const std::string &name, int default_score,
                   const std::string &sequence);
    int get_id(const std::string &name) const;

    void add_edge(int u, int v);

    void write_internal_format(std::ostream &out) const;

    void set_scores();
};

void print_path_names(const Graph &g, const std::vector<int> &path,
                      std::ostream &out);

void print_path_names(const Graph &g, const std::vector<std::string> &path,
                      std::ostream &out);
