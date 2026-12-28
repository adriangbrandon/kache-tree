// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 8/5/25.
//


#include <iostream>
#include <vector>
#include <file.hpp>
#include <kache_tree.hpp>


typedef std::vector<std::vector<int64_t>> adj_list_type;

void showpoints(const std::vector<uint32_t> &data) {
    uint64_t m = data.size()/2;
    std::cout << "Points  " << m/2 << std::endl ;
    for (auto i=0;i<4;i++) {
        std::cout << "(" << data[i*2] << ", " << data[i*2+1] << ")" ;
    }
    std::cout << " ... "  ;
    for (auto i=m-4;i<m;i++) {
        std::cout << "(" << data[i*2] << ", " << data[i*2+1] << ")" ;
    }
    std::cout << std::endl;
}
int main(int argc, char **argv) {

    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <infile> <outfile>" << std::endl;
        std::cerr << "\t -infile should have extension infile.pairs" << std::endl;
        std::cerr << "\t -outfile should have extension outfile.pairs" << std::endl;

        exit(1);
    }

    std::string infile  = argv[1];
    std::string outfile = argv[2];


    std::vector<uint32_t> data;
    std::cout << "[" << infile << "] read" << std::endl;
    util::file::read_from_file(infile, data);
    uint64_t m = data.size()/2;

    std::cout << "[ DATA READ ]::" << std::endl;
    showpoints(data);

    /* insert into set of points values <data[i*2+1], data[i*2]> */

    std::set<std::pair<uint32_t, uint32_t>> points;
    for (auto i=0;i<m;i++) {
        std::pair<uint32_t, uint32_t> p;
        p.first = data[i*2+1];
        p.second = data[i*2];
        points.insert(p);
    } //sorted by 1st coordinate

    std::vector<uint32_t> data_transp;
    for (auto pair : points) {
        data_transp.push_back(pair.first);
        data_transp.push_back(pair.second);
    }

    std::cout << "[ DATA WRITTEN ]::" << std::endl;
    showpoints(data_transp);

    util::file::write_to_file(outfile, data_transp);
    std::cout << "["<< outfile <<"]::" << data_transp.size()/2 << " points written (sorted by y)" << std::endl;




    return 0;
}