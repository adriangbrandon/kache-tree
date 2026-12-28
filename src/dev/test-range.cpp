// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by fari on 22/5/26.
//
#include <iostream>
#include <chrono>
#include <vector>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

int main() {

    std::vector<std::vector<int64_t>> adjacency_lists = {
        {2, 14},
        {},
        {5, 8, 15},
        {5, 12},
        {6, 11, 13},
        {12},
        {12},
        {14},
        {},
        {5},
        {10},
        {1, 10},
        {},
        {9},
        {4},
        {3, 12}
    };

    std::vector<std::vector<int64_t>> adjacency_lists1 = {
        {2},
        {},
        {5},
        {5},
        {6},
        {},
        {},
        {}
    };

    std::vector<std::vector<int64_t>> adjacency_lists_2 = {
        {},
        {},
        {},
        {5,6},
        {},
        {},
        {},
        {}
    };

    cds::kache_tree<> k2(adjacency_lists, 4);


    auto points = k2.get_points();
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }


    uint64_t v, c;

    /*for(uint64_t i = 25; i < 30; ++i) {
        std::cout << "Node: " << i << std::endl;
        std::cout << "Parent: " << k2.parent(i) << std::endl;
    }*/


    std::vector<std::pair<uint32_t, uint32_t>> res = {};

    uint32_t p1,  p2,  q1,  q2;
//    p1=1; p2=3; q1=4; q2=5;
//    p1=0; p2=1; q1=2; q2=3;
    p1=0; p2=4; q1=4; q2=7;
    p1=0; p2=1; q1=2; q2=2;
    p1=3; p2=5; q1=5; q2=13;
    std::cout << "range: ["<<p1 << "..."<<p2<<"]" << "["<<q1 << "..."<<q2<<"]" << std::endl;
    k2.rec_range(res,5,k2.dimensions,p1,p2,q1,q2,0,0);

    std::cout << "RESULTS:::::::::" <<  res.size() << std::endl;
    for (auto & p : res) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }
    //void rec_range(&r, 0, uint64_t n,
    //uint32_t p1, uint32_t p2, uint32_t q1, uint32_t q2, uint32_t dp, uint32_t dq)


    return 0;
}