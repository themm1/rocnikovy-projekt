#include "cpp-lib/GfaReader.h"

#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char **argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    if (argc < 2) {
        std::cerr << "Usage: ./gfa_parser graph.gfa\n";
        return 1;
    }
    std::string filename = argv[1];

    std::ifstream stream(filename);
    if (!stream) {
        std::cerr << "Failed to open file " << filename << "\n";
        return 1;
    }

    try {
        GfaReadOptions opt;
        auto rr = read_gfa(stream, opt);
        rr.graph.write_internal_format(std::cout);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 2;
    }
}
