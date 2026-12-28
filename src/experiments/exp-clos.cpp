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
#include <file.hpp>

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

    std::string matrices_dir = argv[1];

    auto files = util::file::read_directory(matrices_dir);
    std::sort(files.begin(), files.end());

    std::vector<cds::kache_tree<>> m_matrices(files.size());
    uint64_t space = 0, aux;
    std::cout << "Reading matrices..." << std::flush;

    uint32_t nmatrices =0;
    for(auto & file : files) {
        std::string file_path = matrices_dir + "/" + file;
        std::cout << "[" << file_path << "]" << std::endl;
        sdsl::load_from_file(m_matrices[nmatrices], file_path);
        aux = sdsl::size_in_bytes(m_matrices[nmatrices]);
        std::cout << "[" << file_path << "] bytes: " << aux << std::endl;
        space += aux;
        //sdsl::write_structure<sdsl::format_type::JSON_FORMAT>(m_matrices[nmatrices], file_path + ".json");
        //sdsl::write_structure<sdsl::format_type::HTML_FORMAT>(m_matrices[nmatrices], file_path + ".html");
        nmatrices++;
    }
    std::cout << " done. [" << space << " B]" << std::endl;

    cds::kache_tree<> tmp;
    uint64_t sum = 0;

    
    std::cout << "Mult..." << std::flush;
    sum = 0;
    auto t1 = std::chrono::high_resolution_clock::now();
    for(uint32_t i = 0; i < nmatrices; ++i){
        /*auto a = m_matrices[i-1].get_points();
        std::cout << "Matrix " << (i-1) << " [" << a.size() << "]" << std::endl;
        print_points(a);
        auto b = m_matrices[i].get_points();
        std::cout << "Matrix " << (i) << " [" << b.size() << "]" << std::endl;
        print_points(b);*/
        cds::op::clos(tmp, m_matrices[i], 1);
        /*auto v = tmp.get_points();
        std::cout << v.size() << std::endl;*/
        /*std::cout << "Matrix TMP" << std::endl;
        print_points(v);
        matrix_type r(1024, std::vector<bool>(1024, false));
        matrix_type ma(1024, std::vector<bool>(1024, false));
        matrix_type mb(1024, std::vector<bool>(1024, false));
        points2matrix(a, ma); points2matrix(b, mb);
        mult(r, ma, mb);
        for(uint32_t j = 0; j < v.size(); ++j) {
            if(!r[v[j].first][v[j].second]) {
                std::cout << "Error in mult: (" << v[j].first << ", " << v[j].second << ")" << std::endl;
                std::cout << "Expected: " << r[v[j].first][v[j].second] << std::endl;
            }else {
                std::cout << "OK: (" << v[j].first << ", " << v[j].second << ")" << std::endl;
            }
        }*/
        sum += tmp.get_elems();
        //std::cout << "[" << i << "] " << tmp.get_elems() << std::endl;
        //auto v = tmp.get_points();
        //print_points(v);
    }
    auto t2 =  std::chrono::high_resolution_clock::now();
    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2-t1).count();
    //std::cerr << space << ";" << ns / (double) ((nmatrices)*NANO_TO_MILLI) << std::endl;
    //    std::cerr << space << ";" << ns / (double) ((nmatrices)*NANO_TO_MILLI) << std::endl;
    std::cerr << space/(nmatrices) << ";" << ns / (double) ((nmatrices)*NANO_TO_MILLI) << std::endl;
    std::cout << " done. [" << sum << "]" << std::endl;


}
