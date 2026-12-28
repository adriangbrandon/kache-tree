// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 2/5/25.
//


#include <vector>
#include <cstdint>
#include <random>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

typedef std::vector<std::vector<bool>> matrix_type;
typedef std::vector<std::vector<int64_t>> adjlist_type;


std::pair<uint32_t, uint32_t> random_point(uint32_t size){
    uint32_t y = rand() % size;
    uint32_t x = rand() % size;
    return {x, y};
}

void print(matrix_type &m) {
    for(uint64_t i = 0; i < m.size(); ++i) {
        for(uint64_t j = 0; j < m[i].size(); ++j) {
            std::cout << m[i][j] << " ";
        }
        std::cout << std::endl;
    }
}

uint32_t mult(matrix_type &r, matrix_type &a, matrix_type &b){
    auto n = a.size();
    auto m = a[0].size();
    auto p = b[0].size();
    r.resize(n);
    for(auto & row : r) {
        row.resize(p);
    }
    for(auto i = 0; i < n; ++i) {
        for(auto j = 0; j < p; ++j) {
            r[i][j] = false;
            for(auto k = 0; k < m; ++k) {
                r[i][j] = r[i][j] || (a[i][k] && b[k][j]);
            }
        }
    }
    uint32_t points = 0;
    for(auto i = 0; i < n; ++i) {
        for(auto j = 0; j < p; ++j) {
            if (r[i][j]) ++points;
        }
    }
    return points;
}


uint32_t sum(matrix_type &r, matrix_type &a, matrix_type &b){
    auto n = a.size();
    auto m = a[0].size();
    r.resize(n);
    for(auto & row : r) {
        row.resize(m);
    }
    uint32_t points = 0;
    for(auto i = 0; i < n; ++i) {
        for(auto j = 0; j < m; ++j) {
            r[i][j] = a[i][j] || b[i][j];
            if (r[i][j]) ++points;
        }
    }
    return points;
}

void matrix2list(matrix_type &m, adjlist_type &l){
    auto n = m.size();
    l.resize(n);
    for(auto i = 0; i < n; ++i) {
        for(auto j = 0; j < n; ++j) {
            if(m[i][j]) {
                l[i].push_back(j);
            }
        }
    }
}

void points2matrix(std::vector<std::pair<uint32_t, uint32_t>> &points, matrix_type &m) {
    for(auto &p : points) {
        m[p.first][p.second] = true;
    }
}

bool test_sum(uint32_t size, uint64_t m){
    matrix_type a(size, std::vector<bool>(size, false));
    matrix_type b(size, std::vector<bool>(size, false));
    matrix_type r(size, std::vector<bool>(size, false));
    std::pair<uint32_t, uint32_t> p;
    for(auto i = 0; i < m; ++i) {
        do {
            p = random_point(size);
        }while(a[p.first][p.second]);
        a[p.first][p.second] = true;
        do {
            p = random_point(size);
        }while(b[p.first][p.second]);
        b[p.first][p.second] = true;
    }
    uint32_t ps = sum(r, a, b);
    print(a);
    std::cout << "=================" << std::endl;
    print(b);
    adjlist_type la, lb;
    matrix2list(a, la);
    matrix2list(b, lb);
    a.clear(); b.clear();
    a.shrink_to_fit(); b.shrink_to_fit();
    cds::kache_tree<> kt_a(la, 8); //TODO: check block size
    cds::kache_tree<> kt_b(lb, 8);
    cds::kache_tree<> kt_r;
    //kt_a.print(); kt_b.print();
    cds::op::sum(kt_r, kt_a, kt_b);
    //kt_r.print();

    auto points = kt_r.get_points();
    if (ps != points.size()) {
        std::cout << "Error in sum: expected " << ps << " points, got " << points.size() << std::endl;
        std::cout << "Matrix Expected"  << std::endl;
        print(r);
        matrix_type kt_m(r.size(), std::vector<bool>(r[0].size(), false));
        points2matrix(points, kt_m);
        std::cout << "Matrix Obtained" << std::endl;
        print(kt_m);
        return false;
    }
    for(auto i = 0; i < points.size(); ++i) {
        auto row = points[i].first;
        auto col = points[i].second;
        if(!r[row][col]) {
            std::cout << "Error in sum: (" << row << ", " << col << ")" << std::endl;
            std::cout << "Expected: " << r[row][col] << std::endl;
            print(r);
            return false;
        }
    }
    std::cout << "Everything is OK!" << std::endl;
    return true;
}

bool test_mult(uint32_t size, uint64_t m){
    matrix_type a(size, std::vector<bool>(size, false));
    matrix_type b(size, std::vector<bool>(size, false));
    matrix_type r(size, std::vector<bool>(size, false));
    std::pair<uint32_t, uint32_t> p;
    for(auto i = 0; i < m; ++i) {
        do {
            p = random_point(size);
        }while(a[p.first][p.second]);
        a[p.first][p.second] = true;
        do {
            p = random_point(size);
        }while(b[p.first][p.second]);
        b[p.first][p.second] = true;
    }
    uint32_t ps = mult(r, a, b);
    std::cout << "=================" << std::endl;
    print(a);
    std::cout << "=================" << std::endl;
    print(b);
    adjlist_type la, lb;
    matrix2list(a, la);
    /*std::cout << "========LA=========" << std::endl;
    for(auto &e : la) {
        for(auto &ee : e) {
            std::cout << ee << " ";
        }
        std::cout << std::endl;
    }*/
    matrix2list(b, lb);
    /*std::cout << "========LB=========" << std::endl;
    for(auto &e : lb) {
        for(auto &ee : e) {
            std::cout << ee << " ";
        }
        std::cout << std::endl;
    }*/
    a.clear(); b.clear();
    a.shrink_to_fit(); b.shrink_to_fit();
    cds::kache_tree<> kt_a(la, 8); //TODO: check block size
    cds::kache_tree<> kt_b(lb, 8);
    cds::kache_tree<> kt_r;
    kt_a.print(); kt_b.print();
    cds::op::mult(kt_r, kt_a, kt_b);
    //kt_r.print()

    auto points = kt_r.get_points();
    if (kt_r.get_elems() != points.size()) {
        std::cout << "Error in elems" << std::endl;
        exit(0);
    }
    if (ps != points.size()) {
        std::cout << "Error in mult: expected " << ps << " points, got " << points.size() << std::endl;
        std::cout << "Matrix Expected"  << std::endl;
        print(r);
        matrix_type kt_m(r.size(), std::vector<bool>(r[0].size(), false));
        points2matrix(points, kt_m);
        std::cout << "Matrix Obtained" << std::endl;
        print(kt_m);
        return false;
    }
    for(auto i = 0; i < points.size(); ++i) {
        auto row = points[i].first;
        auto col = points[i].second;
        if(!r[row][col]) {
            std::cout << "Error in mult: (" << row << ", " << col << ")" << std::endl;
            std::cout << "Expected: " << r[row][col] << std::endl;
            std::cout << "Matrix Expected"  << std::endl;
            print(r);
            matrix_type kt_m(r.size(), std::vector<bool>(r[0].size(), false));
            points2matrix(points, kt_m);
            std::cout << "Matrix Obtained" << std::endl;
            print(kt_m);
            return false;
        }
    }
    std::cout << "Everything is OK!" << std::endl;
    return true;
}

int main(){
    /*for(auto i = 0; i < 100; ++i) {
        if(!test_sum(16, 10)) {
            exit(0);
        }
    }*/
    for(auto i = 0; i < 1000; ++i) {
        if(!test_mult(1000, 8000)){
            exit(0);
        }
    }
    return 0;
}



