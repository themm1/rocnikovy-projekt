#include "GfaReader.h"

#include <algorithm>
#include <charconv>
#include <stdexcept>

static std::vector<std::string>
_split_on_char(const std::string &line, const std::vector<char> &split_chars) {
    std::vector<std::string> toks;
    std::string cur;
    for (char c : line) {
        if (std::find(split_chars.begin(), split_chars.end(), c) !=
            split_chars.end()) {
            if (!cur.empty()) {
                toks.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty())
        toks.push_back(cur);
    return toks;
}

GfaReadResult read_gfa(std::istream &in, const GfaReadOptions &opt) {
    GfaReadResult rr;
    GfaReadOptions opts;

    std::string line;
    int p_seen = 0;
    while (std::getline(in, line)) {
        if (line.empty())
            continue;
        auto toks = _split_on_char(line, {' ', '\t'});
        if (toks.empty())
            continue;

        const std::string &type = toks[0];
        if (type == "S") {
            if (toks.size() < 3) {
                throw std::runtime_error("invalid S line (expected at least 3 fields)");
            }
            const std::string &name = toks[1];
            rr.graph.add_vertex(name, opts.default_score, toks[2]);
            int id = rr.graph.get_id(name);
            rr.graph.scores[id] = opts.default_score;
        } else if (type == "L") {
            if (toks.size() < 6) {
                throw std::runtime_error("invalid L line (expected at least 6 fields)");
            }
            const std::string &from = toks[1];
            const std::string &from_or = toks[2];
            const std::string &to = toks[3];
            const std::string &to_or = toks[4];
            if (opt.require_positive_orientation) {
                if (from_or != "+" || to_or != "+") {
                    throw std::runtime_error("negative orientation edges are not supported");
                }
            }
            int u = rr.graph.get_id(from);
            int v = rr.graph.get_id(to);
            rr.graph.add_edge(u, v);
        } else if (type == "W" && opt.parse_expected_paths_from_W) {
            if (toks.size() < 7) {
                throw std::runtime_error("invalid W line (expected at least 7 fields)");
            }
            const std::string &sample_id = toks[1];
            if (opt.expected_walk_sample_id &&
                sample_id != *opt.expected_walk_sample_id) {
                continue;
            }

            auto path = _split_on_char(toks[6], {'<', '>'});

            // If haplotype id is present (GFA1.1: W sample hap contig ... walk),
            // prefer assigning it deterministically.
            int hap = -1;
            if (toks.size() >= 3) {
                const std::string &hap_s = toks[2];
                auto *b = hap_s.data();
                auto *e = hap_s.data() + hap_s.size();
                (void)std::from_chars(b, e, hap);
            }

            if (hap == 0) {
                rr.path1 = std::move(path);
            } else if (hap == 1) {
                rr.path2 = std::move(path);
            } else {
                if (p_seen == 0)
                    rr.path1 = std::move(path);
                else
                    rr.path2 = std::move(path);
                p_seen++;
            }
        }
    }
    rr.graph.set_scores();
    return rr;
}
