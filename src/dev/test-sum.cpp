// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 27/4/25.
//

#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

int main() {

    std::vector<std::vector<int64_t>> adj_1 = {
        {2, 14},
        {},
        {15},
        {},
        {6, 11},
        {},
        {12},
        {},
        {},
        {},
        {10},
        {10},
        {},
        {9},
        {},
        {12}
    };

    std::vector<std::vector<int64_t>> adj_2 = {
        {},
        {},
        {5},
        {5,12},
        {13},
        {12},
        {},
        {14},
        {},
        {5},
        {},
        {1},
        {},
        {},
        {4},
        {3}

    };

    std::vector<std::vector<int64_t>> sumada = {
        {2, 14},
        {},
        {5, 15},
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

    cds::kache_tree<> kt_1(adj_1, 4);
    cds::kache_tree<> kt_2(adj_2, 4);

    /*auto points = kt_1.get_points();
    std::cout << "Kache-1 tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }*/

    /*points = kt_2.get_points();
    std::cout << "Kache-2 tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }*/

    cds::kache_tree<> kt_r;
    cds::op::sum(kt_r, kt_1, kt_2);
    kt_r.print();

    auto points = kt_r.get_points();
    std::cout << "Resulting tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }



    return 0;
}