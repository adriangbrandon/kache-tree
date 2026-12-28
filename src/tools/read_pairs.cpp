// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 8/5/25.
//


#include <iostream>
#include <vector>
#include <file.hpp>

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <pairs>" << std::endl;
        exit(1);
    }
    std::string pairs = argv[1];
    std::vector<uint32_t> coords;

    util::file::read_from_file(pairs, coords);

    std::cout << "Pairs: " << coords.size() << std::endl;
    for(size_t i = 0; i < coords.size(); i += 2) {
        std::cout << "Point (" << coords[i] << ", " << coords[i+1] << ")" << std::endl;
    }

}