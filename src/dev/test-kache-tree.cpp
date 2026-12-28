// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 20/4/25.
//

#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

int main() {

    /*std::vector<std::vector<int64_t>> adjacency_lists = {
            {0, 2},
            {0, 3},
            {2},
            {},
            {7},
            {},
            {7},
            {0,1}
    };

    cds::kache_tree<> k2(adjacency_lists, 4);

    auto points = k2.get_points();
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }

    std::stack<uint64_t> nodes;
    nodes.emplace(k2.root());

    uint64_t v, c;
    uint8_t louds;
    while(!nodes.empty()) {
        v = nodes.top();
        nodes.pop();
        std::cout << "Node: " << v << std::endl;
        louds = k2.read_louds(v);
        c = k2.children(louds);
        auto r = k2.range_leaves(louds, v);
        std::cout << "Range: " << r.first << ", " << r.second << std::endl;
        std::cout << "Children: " << c << std::endl;
        for(uint64_t t = 1; t <= c; ++t){
            auto child = k2.child(louds, v, t, c);
            std::cout << "Child " << t << ": " << child << std::endl;
            if(!k2.is_leaf(child)) {
                nodes.emplace(child);
            }
        }
    }*/

    /*for(uint64_t i = 25; i < 30; ++i) {
        std::cout << "Node: " << i << std::endl;
        std::cout << "Parent: " << k2.parent(i) << std::endl;
    }*/

    std::vector<std::vector<int64_t>> a = {
        {4},
        {5, 7},
        {2, 6},
        {7},
        {0},
        {1},
        {2},
        {3}
    };

    std::vector<std::vector<int64_t>> b = {
        {7},
        {6},
        {2, 5},
        {4},
        {0, 7},
        {1},
        {2},
        {3}
    };

    cds::kache_tree<> kt_a(a, 4);
    cds::kache_tree<> kt_b(b, 4);
    cds::kache_tree<> kt_c;
    cds::op::op_and(kt_c, kt_a, kt_b);
    auto points = kt_c.get_points();
    for (const auto &p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }

    std::vector<double> vec(kt_a.dimensions);
    for (uint64_t i = 0; i < kt_a.dimensions; ++i) {
        vec[i] = i + 1; // Fill the vector with values 1, 2, ..., dimensions
    }
    std::vector<double> res;
    cds::op::mult_vec(res, kt_a, vec);

    for (uint64_t i = 0; i < kt_a.dimensions; ++i) {
        std::cout << res[i] << std::endl;
    }

    return 0;
}