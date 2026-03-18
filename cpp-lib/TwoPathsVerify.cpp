#include "TwoPathsVerify.h"

#include <cassert>
#include <unordered_set>
#include <vector>

bool is_valid_path(const Graph &g, const std::vector<int> &path) {
    if (path.empty())
        return false;
    for (int u : path) {
        if (u < 0 || u >= (int)g.edges.size())
            return false;
    }
    for (int i = 0; i + 1 < (int)path.size(); i++) {
        int u = path[i];
        int v = path[i + 1];
        bool ok = false;
        for (int w : g.edges[u]) {
            if (w == v) {
                ok = true;
                break;
            }
        }
        if (!ok)
            return false;
    }
    return true;
}

double score_two_paths(const Graph &g, const std::vector<int> &p1,
                       const std::vector<int> &p2, Fraction alpha) {
    std::unordered_set<int> p1_set(p1.begin(), p1.end());
    int64_t res = 0;
    for (int u : p1)
        res += (int64_t)g.scores[u] * alpha.denominator;
    for (int u : p2) {
        if (p1_set.find(u) == p1_set.end()) {
            res += (int64_t)g.scores[u] * alpha.denominator;
        } else {
            res += (int64_t)g.scores[u] * alpha.numerator;
        }
    }
    return (double)res / (double)alpha.denominator;
}

std::vector<int> get_freq_table(const Graph &g,
                                const std::vector<std::string> &path1,
                                const std::vector<std::string> &path2) {
    auto p1 = map_names_to_ids(g, path1);
    auto p2 = map_names_to_ids(g, path2);
    // assert(is_valid_path(g, p1));
    // assert(is_valid_path(g, p2));
    std::vector<int> table(g.names.size(), 0);
    for (int u : p1) {
        table[u]++;
    }
    for (int u : p2) {
        table[u]++;
    }
    return table;
}

std::vector<int> map_names_to_ids(const Graph &g,
                                  const std::vector<std::string> &names) {
    std::vector<int> ids;
    ids.reserve(names.size());
    for (const auto &nm : names) {
        ids.push_back(g.get_id(nm));
    }
    return ids;
}
