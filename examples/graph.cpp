// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

// Loads a graph from a text file (one "source target" edge per line), stores it as a
// Kache-tree, and computes the pairs of nodes connected by two edges and by any path.
#include <algorithm>
#include <fstream>
#include <iostream>
#include <vector>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <edges.txt> [output.kache]" << std::endl;
        return 1;
    }
    std::ifstream in(argv[1]);
    std::vector<uint32_t> coords; // row_0, col_0, row_1, col_1, ...
    uint32_t src, tgt, nodes = 2;
    while (in >> src >> tgt) {
        coords.push_back(src);
        coords.push_back(tgt);
        nodes = std::max(nodes, std::max(src, tgt) + 1);
    }
    if (coords.empty()) {
        std::cerr << "No edges in " << argv[1] << std::endl;
        return 1;
    }

    cds::kache_tree<> G(coords, nodes, 512), two_steps, paths;
    std::cout << "Graph: " << nodes << " nodes, " << G.get_elems() << " edges, "
              << sdsl::size_in_bytes(G) << " bytes" << std::endl;

    cds::op::mult(two_steps, G, G);
    std::cout << "Pairs at distance two (G x G): " << two_steps.get_elems() << std::endl;

    cds::op::clos(paths, G, true);
    std::cout << "Connected pairs (closure of G): " << paths.get_elems() << std::endl;

    if (argc > 2) {
        sdsl::store_to_file(G, argv[2]); // read it back with sdsl::load_from_file
        std::cout << "Stored in " << argv[2] << std::endl;
    }
    return 0;
}
