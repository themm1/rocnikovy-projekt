#include "Suurballe.h"

#include <algorithm>
#include <cassert>
#include <map>
#include <queue>
#include <stdexcept>
#include <utility>
#include <vector>

using std::map;
using std::pair;
using std::priority_queue;
using std::queue;
using std::vector;

namespace {

struct Edge {
    int target;
    int64_t weight;
    bool free;
    bool back;
    int64_t reweighted_weight = -1;
};

struct ShortestPathSuff {
    vector<int64_t> distances;
    map<int, int> sp_parents;
};

struct InternalResult {
    int64_t cost = 0;
    vector<int> path1, path2;
};

struct NetworkWithCapacity1 {
    int N = 0;
    Fraction alpha;
    vector<vector<Edge>> network;

    NetworkWithCapacity1(const vector<vector<int>> &edges,
                         const vector<int> &scores, Fraction alpha)
        : alpha(alpha) {
        network.assign(4 * (int)edges.size(), {});
        N = (int)network.size();

        for (int i = 0; i < (int)edges.size(); i++) {
            int u = 4 * i;
            network[u].push_back(Edge{u + 2, -alpha.denominator * (int64_t)scores[i],
                                     true, false});
            network[u + 1].push_back(
                Edge{u + 3, -alpha.numerator * (int64_t)scores[i], true, false});
            network[u + 2].push_back(Edge{u, -alpha.denominator * (int64_t)scores[i],
                                         false, true});
            network[u + 3].push_back(
                Edge{u + 1, -alpha.numerator * (int64_t)scores[i], false, true});

            for (int j : edges[i]) {
                int v = 4 * j;
                for (int x = 0; x < 2; x++) {
                    for (int y = 0; y < 2; y++) {
                        network[u + x + 2].push_back(Edge{v + y, 0, true, false});
                        network[v + y].push_back(Edge{u + x + 2, 0, false, true});
                    }
                }
            }
        }
    }

    ShortestPathSuff getDistsAcyclic(int start) {
        vector<bool> visited(N, false);
        queue<int> q;
        q.push(start);
        visited[start] = true;
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (const Edge &e : network[u]) {
                if (!visited[e.target] && e.free) {
                    visited[e.target] = true;
                    q.push(e.target);
                }
            }
        }

        vector<int> indegs(N, 0);
        for (int u = 0; u < N; u++) {
            for (const Edge &e : network[u]) {
                if (visited[e.target] && e.back)
                    indegs[u]++;
            }
        }

        map<int, int> sp_parents;
        vector<int64_t> dists(N, 1);
        dists[start] = 0;
        vector<int> ready = {start};
        while (!ready.empty()) {
            int u = ready.back();
            ready.pop_back();
            if (!visited[u])
                continue;
            for (Edge &e : network[u]) {
                if (!e.free)
                    continue;
                int v = e.target;
                indegs[v]--;
                if (dists[v] == 1 || dists[u] + e.weight < dists[v]) {
                    dists[v] = dists[u] + e.weight;
                    sp_parents[v] = u;
                }
                if (indegs[v] == 0)
                    ready.push_back(v);
            }
        }
        return {dists, sp_parents};
    }

    ShortestPathSuff getDistsPositiveWeights(int source) {
        vector<int64_t> dists(N, -1);
        using P = pair<int64_t, int>;
        priority_queue<P, vector<P>, std::greater<P>> pq;
        dists[source] = 0;
        pq.push({0, source});
        map<int, int> sp_parents;

        while (!pq.empty()) {
            auto [cur_dist, u] = pq.top();
            pq.pop();
            if (dists[u] != -1 && cur_dist > dists[u])
                continue;
            for (const Edge &e : network[u]) {
                if (!e.free)
                    continue;
                int v = e.target;
                int64_t w = e.reweighted_weight;
                assert(w >= 0);
                if (dists[v] == -1 || dists[u] + w < dists[v]) {
                    dists[v] = dists[u] + w;
                    sp_parents[v] = u;
                    pq.push({dists[v], v});
                }
            }
        }
        return {dists, sp_parents};
    }

    vector<int> getPath(const map<int, int> &sp_parents, int s, int t) {
        vector<int> path = {t};
        int u = t;
        while (u != s) {
            auto it = sp_parents.find(u);
            if (it == sp_parents.end()) {
                throw std::runtime_error("no path in shortest path parents");
            }
            int v = it->second;
            path.push_back(v);
            u = v;
        }
        std::reverse(path.begin(), path.end());
        return path;
    }

    void makeResidual(const vector<int> &path) {
        for (int i = 0; i + 1 < (int)path.size(); i++) {
            int u = path[i];
            int v = path[i + 1];
            for (Edge &e : network[u]) {
                if (e.target == v)
                    e.free = false;
            }
        }
        for (int i = (int)path.size() - 1; i > 0; i--) {
            int u = path[i];
            int v = path[i - 1];
            for (Edge &e : network[u]) {
                if (e.target == v)
                    e.free = true;
            }
        }
    }

    void reweight(const vector<int64_t> &dists) {
        for (int u = 0; u < N; u++) {
            for (Edge &e : network[u]) {
                if (e.free && dists[u] != 1 && dists[e.target] != 1) {
                    e.reweighted_weight = e.weight + dists[u] - dists[e.target];
                }
            }
        }
        for (int u = 0; u < N; u++) {
            for (Edge &e : network[u]) {
                if (!e.free)
                    e.reweighted_weight = 0;
            }
        }
    }

    InternalResult computeResult(int source, int sink) {
        InternalResult res;
        vector<vector<int>> paths;
        for (int iter = 0; iter < 2; iter++) {
            int u = source;
            paths.push_back({source});
            bool found = false;
            while (u != sink) {
                for (Edge &e : network[u]) {
                    if (!e.free && !e.back) {
                        e.free = true;
                        res.cost += e.weight;
                        u = e.target;
                        found = true;
                        break;
                    }
                }
                paths.back().push_back(u);
            }
            if (!found)
                break;
        }

        if (paths.size() < 2) {
            throw std::runtime_error("failed to extract two paths");
        }

        for (const auto &path : paths) {
            for (int i = 0; i + 1 < (int)path.size(); i++) {
                int u = path[i];
                int v = path[i + 1];
                for (Edge &e : network[u]) {
                    if (e.target == v)
                        e.free = false;
                }
            }
        }

        res.path1 = paths[0];
        res.path2 = paths[1];
        return res;
    }

    int64_t getOriginalVertexScore(int u) {
        u = 4 * (u / 4);
        int64_t score = 0;
        for (const Edge &e : network[u]) {
            if (!e.back) {
                score = e.weight;
            }
        }
        return score;
    }

    InternalResult getBest2Paths(int source, int target) {
        int s = 4 * source + 3;
        int t = 4 * target;
        auto sps = getDistsAcyclic(s);
        auto path = getPath(sps.sp_parents, s, t);
        reweight(sps.distances);
        makeResidual(path);
        auto sps2 = getDistsPositiveWeights(s);
        auto path2 = getPath(sps2.sp_parents, s, t);
        makeResidual(path2);
        InternalResult res = computeResult(s, t);

        int64_t source_score = getOriginalVertexScore(s);
        res.cost += source_score + alpha.numerator * (source_score / alpha.denominator);
        int64_t target_score = getOriginalVertexScore(t);
        res.cost += target_score + alpha.numerator * (target_score / alpha.denominator);

        return res;
    }
};

vector<std::string> getOriginalPath(const vector<int> &path, const vector<std::string> &names) {
    vector<int> res;
    res.reserve(path.size());
    res.push_back(path[0] / 4);
    for (int u : path) {
        int v = u / 4;
        if (res.back() != v)
            res.push_back(v);
    }
    vector<std::string> names_res;
    for (int x : res) names_res.push_back(names[x]);
    return names_res;
}

} // namespace

TwoPathsResult suurballe_two_paths(const Graph &g, int source, int target,
                                  Fraction alpha) {
    if (source < 0 || target < 0 || source >= (int)g.edges.size() ||
        target >= (int)g.edges.size()) {
        throw std::runtime_error("source/target out of range");
    }

    NetworkWithCapacity1 net(g.edges, g.scores, alpha);
    auto internal = net.getBest2Paths(source, target);
    double opt_score = (double)(-internal.cost) / (double)alpha.denominator;

    TwoPathsResult r;
    r.score = opt_score;
    r.path1 = getOriginalPath(internal.path1, g.names);
    r.path2 = getOriginalPath(internal.path2, g.names);
    return r;
}
