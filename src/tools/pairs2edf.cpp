// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 24/5/25.
//

#include <string>
#include <fstream>
#include <iostream>
#include "file.hpp"

int main(int argc, char **argv) {

    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <pairs_dir> <output_dir>" << std::endl;
        exit(1);
    }

    std::string input_dir = argv[1];
    std::string output_dir = argv[2];

    util::file::create_directory(output_dir);

    const std::string ext = ".pairs";
    std::vector<std::string> files = util::file::read_directory(input_dir);

    for (const auto& filename : files) {
        if (filename.size() <= ext.size() ||
            filename.compare(filename.size() - ext.size(), ext.size(), ext) != 0) {
            continue;
        }

        std::string input_path  = input_dir  + "/" + filename;
        std::string output_path = output_dir + "/" + util::file::remove_extension(filename) + ".txt";

        std::ifstream in(input_path.c_str(), std::ios::binary);
        if (!in.is_open()) {
            std::cerr << "Error opening: " << input_path << std::endl;
            continue;
        }

        std::ofstream out(output_path.c_str());
        uint32_t r, c;
        while (in.read(reinterpret_cast<char*>(&r), sizeof(uint32_t)) &&
               in.read(reinterpret_cast<char*>(&c), sizeof(uint32_t))) {
            out << r << " " << c << "\n";
        }

        std::cout << "Converted: " << input_path << " -> " << output_path << std::endl;
    }

    return 0;
}
