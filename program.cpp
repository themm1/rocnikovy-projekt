#include <bits/stdc++.h>
using namespace std;

// vector printing
template <class T> ostream &operator<<(ostream &out, const vector<T> &cont) {
    out << "[";
    for (const auto &x : cont)
        out << x << ", ";
    out << "]";
    return out;
}

#define dmp(x) cerr << #x << " = " << x << endl
#define dmpn(x) cerr << #x << " = " << x << "; "
using ll = long long;
#define int long long

struct ParserEdge {
    string target_name;
    char from_orient, to_orient;
    string overlap;
};

struct ParserNode {
    string name, genome;
    int score;
    vector<ParserEdge> ngbs;
};

bool dfs_is_acyclic(string u, set<string> &visited, set<string> &parents,
                    map<string, ParserNode> &graph) {
    visited.insert(u);
    parents.insert(u);
    for (ParserEdge e : graph[u].ngbs) {
        string v = e.target_name;
        if (parents.find(v) != parents.end()) {
            return false;
        } else if (visited.find(v) == visited.end()) {
            if (!dfs_is_acyclic(v, visited, parents, graph)) {
                return false;
            }
        }
    }
    parents.erase(u);
    return true;
}

void setScores(map<string, ParserNode> &graph) {
    int i = 1;
    for (auto &[key, val] : graph) {
        graph[key].score = i;
        i++;
    }
}

map<string, ParserNode> parseGraph(ifstream &stream) {
    string line;
    map<string, ParserNode> graph;
    while (getline(stream, line)) {
        istringstream iss(line);

        string type;
        iss >> type;
        vector<int> vertices;
        if (type == "S") {
            string name, genome;
            iss >> name >> genome;
            if (graph.find(name) == graph.end()) {
                graph[name] =
                    ParserNode{name, genome, -1, vector<ParserEdge>()};
            }
            if (graph[name].name == " ") {
                graph[name].name = name;
            }
        } else if (type == "L") {
            string from, to, overlap;
            char from_orient, to_orient;
            iss >> from >> from_orient >> to >> to_orient >> overlap;
            graph[from].ngbs.push_back(
                ParserEdge{to, from_orient, to_orient, overlap});
        }
        string token;
        while (iss >> token)
            ;
    }
    setScores(graph);
    // set<string> visited, parents;
    // bool acyclic = true;
    // for (auto [name, node] : graph) {
    //     if (visited.find(name) == visited.end()) {
    //         if (!dfs_is_acyclic(name, visited, parents, graph)) {
    //             acyclic = false;
    //         }
    //     }
    // }
    // cout << "Is acyclic: " << ((acyclic) ? "true" : "false") << endl;
    return graph;
}

struct Fraction {
    int numerator, denominator;
};

struct Edge {
    int target;
    int weight;
    bool free, back;
    int reweighted_weight = -1;
};

struct Result {
    int cost = 0;
    vector<int> path1, path2;
};

struct ShortestPathSuff {
    vector<int> distances;
    map<int, int> sp_parents;
};

struct NetworkWithCapacity1 {
    int N;
    Fraction alpha;
    vector<vector<Edge>> network;
    unordered_map<string, int> numbering;

    NetworkWithCapacity1(map<string, ParserNode> &original_graph,
                         Fraction alpha) {
        network.assign(4 * original_graph.size(), {});
        this->alpha = alpha;
        N = network.size();

        int i = 0;
        for (auto [name, node] : original_graph) {
            numbering[name] = i;
            i += 4;
        }
        for (auto [name, node] : original_graph) {
            int u = numbering[name];
            network[u].push_back(
                Edge{u + 2, -alpha.denominator * node.score, true, false});
            network[u + 1].push_back(
                Edge{u + 3, -alpha.numerator * node.score, true, false});
            network[u + 2].push_back(
                Edge{u, -alpha.denominator * node.score, false, true});
            network[u + 3].push_back(
                Edge{u + 1, -alpha.numerator * node.score, false, true});
            for (ParserEdge pe : node.ngbs) {
                int v = numbering[pe.target_name];
                for (int x = 0; x < 2; x++) {
                    for (int y = 0; y < 2; y++) {
                        network[u + x + 2].push_back(
                            Edge{v + y, 0, true, false});
                        network[v + y].push_back(
                            Edge{u + x + 2, 0, false, true});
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
            for (Edge e : network[u]) {
                if (!visited[e.target] && e.free) {
                    visited[e.target] = true;
                    q.push(e.target);
                }
            }
            q.pop();
        }

        vector<int> indegs(N, 0);
        for (int u = 0; u < N; u++) {
            for (Edge &e : network[u]) {
                if (visited[e.target] && e.back) {
                    indegs[u]++;
                }
            }
        }
        map<int, int> sp_parents;
        vector<int> dists(N, 1);
        dists[start] = 0;
        vector<int> ready = {start};
        while (!ready.empty()) {
            int u = ready.back();
            ready.pop_back();
            if (visited[u]) {
                for (Edge &e : network[u]) {
                    if (!e.free)
                        continue;
                    int v = e.target;
                    indegs[v]--;
                    if (dists[v] == 1 || dists[u] + e.weight < dists[v]) {
                        dists[v] = dists[u] + e.weight;
                        sp_parents[v] = u;
                    }
                    if (indegs[e.target] == 0) {
                        ready.push_back(e.target);
                    }
                }
            }
        }
        return {dists, sp_parents};
    }

    ShortestPathSuff getDistsPositiveWeights(int source) {
        int N = network.size();
        vector<int> dists(N, -1);
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;

        dists[source] = 0;
        pq.push({0, source});
        map<int, int> sp_parents;
        while (!pq.empty()) {
            auto [cur_dist, u] = pq.top();
            pq.pop();

            if (dists[u] != -1 && cur_dist > dists[u])
                continue;
            for (Edge e : network[u]) {
                if (!e.free)
                    continue;
                int v = e.target;
                int weight = e.reweighted_weight;
                assert(weight >= 0);
                if (dists[v] == -1 || dists[u] + weight < dists[v]) {
                    dists[v] = dists[u] + weight;
                    sp_parents[v] = u;
                    pq.push({dists[v], v});
                }
            }
        }
        return {dists, sp_parents};
    }

    vector<int> getPath(map<int, int> sp_parents, int s, int t) {
        vector<int> path = {t};
        int u = t;
        while (u != s) {
            int v = sp_parents[u];
            path.push_back(v);
            u = v;
        }
        reverse(path.begin(), path.end());
        return path;
    }

    void makeResidual(vector<int> &path) {
        for (int i = 0; i < path.size() - 1; i++) {
            for (Edge &e : network[path[i]]) {
                if (e.target == path[i + 1]) {
                    e.free = false;
                }
            }
        }
        for (int i = path.size() - 1; i > 0; i--) {
            for (Edge &e : network[path[i]]) {
                if (e.target == path[i - 1]) {
                    e.free = true;
                }
            }
        }
    }

    void printNotFree() {
        cout << "Not free forward: " << endl;
        for (int u = 0; u < N; u++) {
            for (Edge &e : network[u]) {
                if (!e.free && !e.back) {
                    dmpn(u);
                    dmp(e.target);
                }
            }
        }
        cout << endl;
    }

    void reweight(vector<int> &dists) {
        for (int u = 0; u < N; u++) {
            for (Edge &e : network[u]) {
                if (e.free && dists[u] != 1 && dists[e.target] != 1) {
                    e.reweighted_weight = e.weight + dists[u] - dists[e.target];
                }
            }
        }
        for (int u = 0; u < N; u++) {
            for (Edge &e : network[u]) {
                if (!e.free) {
                    e.reweighted_weight = 0;
                }
            }
        }
    }

    Result computeResult(int source, int sink) {
        Result res;
        vector<vector<int>> paths;
        for (int i = 0; i < 2; i++) {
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
        for (vector<int> &path : paths) {
            for (int i = 0; i < path.size() - 1; i++) {
                for (Edge &e : network[path[i]]) {
                    if (e.target == path[i + 1]) {
                        e.free = false;
                    }
                }
            }
        }
        res.path1 = paths[0];
        res.path2 = paths[1];
        return res;
    }

    int getOriginalVertexScore(int u) {
        u = 4 * (u / 4);
        int score = 0;
        for (Edge &e : network[u]) {
            if (!e.back) {
                score = e.weight;
            }
        }
        return score;
    }

    Result getBest2Paths(string source, string target) {
        int s = numbering[source] + 3, t = numbering[target];
        auto sps = getDistsAcyclic(s);
        auto path = getPath(sps.sp_parents, s, t);
        reweight(sps.distances);
        makeResidual(path);
        auto sps2 = getDistsPositiveWeights(s);
        auto path2 = getPath(sps2.sp_parents, s, t);
        makeResidual(path2);
        Result res = computeResult(s, t);
        int source_score = getOriginalVertexScore(s);
        res.cost +=
            source_score + alpha.numerator * (source_score / alpha.denominator);
        int target_score = getOriginalVertexScore(t);
        res.cost +=
            target_score + alpha.numerator * (target_score / alpha.denominator);
        return res;
    }
};

map<string, ParserNode> fromNormalTextInput(ifstream &iss) {
    int N2, M2;
    iss >> N2 >> M2;
    map<string, ParserNode> gfa_graph;
    for (int i = 0; i < N2; i++) {
        string name;
        int score;
        iss >> name >> score;
        gfa_graph[name] = ParserNode{name, "", score, {}};
    }
    for (int i = 0; i < M2; i++) {
        string u, v;
        iss >> u >> v;
        gfa_graph[u].ngbs.push_back(ParserEdge{v, 'x', 'x', ""});
    }
    return gfa_graph;
}

bool ends_with(const string &s, const string &suffix) {
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

int32_t main(int32_t argc, char **argv) {
    ios::sync_with_stdio(false);
    cin.tie(0);
    cout.tie(0);
    if (argc < 4) {
        std::cerr << "Usage: ./program <graph.gfa> <sourceVertexName> "
                     "<targetVertexName> <alpha>"
                  << endl;
        return 1;
    }
    string filename = argv[1];
    double alphaDouble = stod(argv[4]);
    const int denominator = 100000;
    Fraction alpha = {(int)round(alphaDouble * (double)denominator),
                      denominator};

    ifstream stream(filename);
    if (!stream) {
        cerr << "Failed to open file " << filename << endl;
        return 1;
    }
    map<string, ParserNode> original_graph;
    if (!ends_with(filename, ".gfa")) {
        original_graph = fromNormalTextInput(stream);
    } else {
        original_graph = parseGraph(stream);
    }
    string source_name = argv[2];
    if (original_graph.find(source_name) == original_graph.end()) {
        cerr << "No vertex in given graph with name " << source_name << endl;
        return 1;
    }
    string target_name = argv[3];
    if (original_graph.find(target_name) == original_graph.end()) {
        cerr << "No vertex in given graph with name " << target_name << endl;
        return 1;
    }
    NetworkWithCapacity1 network(original_graph, alpha);
    Result res = network.getBest2Paths(source_name, target_name);
    cout << "Optimal score is "
         << (double)((-1) * res.cost) / (double)alpha.denominator << endl;
}
