// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

// Converts a text file with one "row column" pair per line into the binary .pairs format
#include <cstdint>
#include <fstream>
#include <iostream>

int main(int argc, char **argv) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <input.txt> <output.pairs>" << std::endl;
        return 1;
    }
    std::ifstream in(argv[1]);
    std::ofstream out(argv[2], std::ios::binary);
    if (!in || !out) {
        std::cerr << "Cannot open the input or the output file" << std::endl;
        return 1;
    }
    uint32_t p[2];
    uint64_t n = 0;
    while (in >> p[0] >> p[1]) {
        out.write((char *) p, sizeof(p));
        ++n;
    }
    if (!in.eof()) {
        std::cerr << "Malformed pair after " << n << " pairs" << std::endl;
        return 1;
    }
    std::cout << n << " pairs written" << std::endl;
    return 0;
}
