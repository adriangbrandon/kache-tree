// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 19/5/25.
//


#include <string>
#include <cstdint>
#include <iostream>
#include <fstream>
#include <set>

std::pair<uint32_t, uint32_t> random_point(uint32_t size){
    uint32_t y = rand() % (size-1)+1;
    uint32_t x = rand() % (size-1)+1;
    return {x, y};
}


int main(int argc, char **argv) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <output> <n> <m>" << std::endl;
        exit(1);
    }

    std::string output = argv[1];
    uint32_t size = atoi(argv[2]);
    uint32_t m = atoi(argv[3]);

    std::set<std::pair<uint32_t, uint32_t>> points;

    std::pair<uint32_t, uint32_t> point;
    for(auto i = 0; i < m; ++i) {
        do {
            point = random_point(size);
        }while(points.find(point) != points.end());
        points.insert(point);
        if (i % 100000 == 0) {
            std::cout << "Generated " << i << " points" << std::endl;
        }
    }

    std::ofstream out(output, std::ios::out | std::ios::binary );
    for (auto p : points) {
        out.write((char*) &p.first, sizeof(uint32_t));
        out.write((char*) &p.second, sizeof(uint32_t));
    }
    out.close();


}