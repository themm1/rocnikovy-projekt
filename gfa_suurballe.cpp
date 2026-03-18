#include "cpp-lib/GfaReader.h"
#include "cpp-lib/Graph.h"
#include "cpp-lib/Suurballe.h"
#include "cpp-lib/Types.h"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

static void usage() {
    std::cerr << "Usage: ./gfa_suurballe <graph.gfa> <sourceName> <targetName> "
                 "<alpha>\n";
}

int main(int argc, char **argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc < 5) {
        usage();
        return 1;
    }

    try {
        std::string gfa_path = argv[1];
        std::string source_name = argv[2];
        std::string target_name = argv[3];
        double alpha_d = std::stod(argv[4]);

        std::ifstream in(gfa_path);
        if (!in) {
            throw std::runtime_error("failed to open file " + gfa_path);
        }

        GfaReadOptions opt;
        opt.parse_expected_paths_from_W = false;
        auto rr = read_gfa(in, opt);
        const Graph &g = rr.graph;

        int s = g.get_id(source_name);
        int t = g.get_id(target_name);
        Fraction alpha = make_alpha(alpha_d);

        auto res = suurballe_two_paths(g, s, t, alpha);

        std::cout << res.score << "\n\n";

        for (std::string name : res.path1) {
            std::cout << name << " ";
        }
        std::cout << "\n\n";
        for (std::string name : res.path2) {
            std::cout << name << " ";
        }
        std::cout << "\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 2;
    }
}
