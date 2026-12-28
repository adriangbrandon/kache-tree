// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 8/5/25.
//

//
// Created by adrian on 8/5/25.
//
#include <iostream>
#include <chrono>
#include <vector>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

#define NANO_TO_MILLI 1000000.0

typedef std::vector<std::vector<bool>> matrix_type;

void print_points(std::vector<std::pair<uint32_t, uint32_t>> &vp) {
    std::sort(vp.begin(), vp.end());
    for (auto & p : vp) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }
}

void summ (matrix_type &r, matrix_type &a, matrix_type &b){
    auto n = a.size();
    auto m = a[0].size(); //    auto p = b[0].size();
    r.resize(n);
    for(auto & row : r) {
        row.resize(m);
        //row.resize(p);
    }
    for(auto i = 0; i < n; ++i) {
        for(auto j = 0; j < m; ++j) {
            r[i][j] = a[i][j] || b[i][j];
        }
    }
}

void points2matrix(std::vector<std::pair<uint32_t, uint32_t>> &points, matrix_type &m) {
    for(auto &p : points) {
        m[p.first][p.second] = true;
    }
}


int main(int argc, char **argv) {

    std::string base_name = argv[1];


    std::vector<cds::kache_tree<>> m_matrices(20);
    uint64_t space = 0;
    std::cout << "Reading matrices..." << std::flush;

    for (uint32_t i=0; i<m_matrices.size(); i++) {
        std::string file = base_name + "." + std::to_string(i+1) + ".kache";
        std::cout << "[" << file << "]" << std::endl;
        sdsl::load_from_file(m_matrices[i], file);
        space += sdsl::size_in_bytes(m_matrices[i]);
    }
    std::cout << " done. [" << space << " B]" << std::endl;

    cds::kache_tree<> tmp;
    uint64_t sum = 0;

    std::cout << "Sum..." << std::flush;
    sum = 0;
    auto t1 = std::chrono::high_resolution_clock::now();
    for(uint32_t i = 1; i < 20; ++i){
        /*
        auto a = m_matrices[i-1].get_points();
        std::cout << "Matrix " << (i-1) << " [" << a.size() << "]" << std::endl;
        //print_points(a);
        auto b = m_matrices[i].get_points();
        std::cout << "Matrix " << (i) << " [" << b.size() << "]" << std::endl;
        //print_points(b);
        */

        cds::op::sum(tmp, m_matrices[i-1], m_matrices[i]);

        /*// TEST
        auto v = tmp.get_points();

        //std::cout << "Matrix TMP" << std::endl;
        //print_points(v);
        matrix_type r(1024, std::vector<bool>(1024, false));
        matrix_type ma(1024, std::vector<bool>(1024, false));
        matrix_type mb(1024, std::vector<bool>(1024, false));
        points2matrix(a, ma); points2matrix(b, mb);
        summ(r, ma, mb);
        for(uint32_t j = 0; j < v.size(); ++j) {
            if(!r[v[j].first][v[j].second]) {
                std::cout << "Error in sum: (" << v[j].first << ", " << v[j].second << ")" << std::endl;
                std::cout << "Expected: " << r[v[j].first][v[j].second] << std::endl;
                exit(0);
            }else {
                //std::cout << "OK: (" << v[j].first << ", " << v[j].second << ")" << std::endl;
            }
        }
        //sum += v.size();
         */
        sum+=tmp.get_elems();
    }
    auto t2 =  std::chrono::high_resolution_clock::now();
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2-t1).count();
    std::cerr << space << ";" << ns / (double) (19*NANO_TO_MILLI) << std::endl;
    std::cout << " done. [" << sum << " points]" << std::endl;


}
