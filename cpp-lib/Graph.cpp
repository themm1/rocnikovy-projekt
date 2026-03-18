#include "Graph.h"

#include <ostream>
#include <stdexcept>
#include <string>

static void print_spaced(const std::vector<std::string> &items,
                         std::ostream &out) {
    for (size_t i = 0; i < items.size(); i++) {
        if (i)
            out << ' ';
        out << items[i];
    }
}

int Graph::add_vertex(const std::string &name, int score,
                      const std::string &sequence) {
    auto it2 = id_of.find(name);
    if (it2 != id_of.end()) {
        throw std::runtime_error("vertex already exists: " + name);
    }
    int id = (int)names.size();
    id_of.emplace(name, id);
    names.push_back(name);
    scores.push_back(score);
    edges.emplace_back();
    sequences.push_back(sequence);
    return id;
}

int Graph::get_id(const std::string &name) const {
    auto it = id_of.find(name);
    if (it == id_of.end()) {
        throw std::runtime_error("unknown vertex: " + name);
    }
    return it->second;
}

void Graph::add_edge(int u, int v) {
    if (u < 0 || v < 0 || u >= (int)edges.size() || v >= (int)edges.size()) {
        throw std::runtime_error("add_edge: vertex id out of range");
    }
    edges[u].push_back(v);
}

void Graph::write_internal_format(std::ostream &out) const {
    out << names.size() << '\n';
    for (int u = 0; u < (int)names.size(); u++) {
        out << names[u] << ' ' << scores[u] << ' ' << edges[u].size() << '\n';
        if (edges[u].empty()) {
            out << 0;
        } else {
            for (int v : edges[u]) {
                out << v << ' ';
            }
        }
        out << '\n';
    }
}

void Graph::set_scores() {
}

void print_path_names(const Graph &g, const std::vector<int> &path,
                      std::ostream &out) {
    std::vector<std::string> names;
    names.reserve(path.size());
    for (int u : path) {
        if (u < 0 || u >= (int)g.names.size()) {
            throw std::runtime_error(
                "print_path_names: vertex id out of range");
        }
        names.push_back(g.names[u]);
    }
    print_spaced(names, out);
}

void print_path_names(const Graph &g, const std::vector<std::string> &path,
                      std::ostream &out) {
    (void)g;
    print_spaced(path, out);
}

