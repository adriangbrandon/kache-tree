// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 24/5/25.
//

#include <webgraph/data-reader.hpp>
#include <string>
#include <vector>
#include <fstream>

#include "file.hpp"

int main(int argc, char **argv) {

    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << "<webgraph>" << std::endl;
        exit(1);
    }

    std::string webgraph = argv[1];
    std::vector<std::vector<int64_t>> adjacency_lists;
    dataset_reader::web_graph::read(webgraph, adjacency_lists, -1);

    std::ofstream out(util::file::remove_extension(webgraph) + ".pairs");
    uint32_t c;
    for (uint32_t r = 0; r < adjacency_lists.size(); ++r) {
        for (size_t i = 0; i < adjacency_lists[r].size(); ++i) {
            c = adjacency_lists[r][i];
            out.write((char*) &r, sizeof(uint32_t));
            out.write((char*) &c, sizeof(uint32_t));
        }
    }
    out.close();
}
