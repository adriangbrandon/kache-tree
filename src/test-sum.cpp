//
// Created by adrian on 27/4/25.
//

#include <k2_tree.hpp>
#include <k2_tree_operations.hpp>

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

    cds::k2_tree_pioneers_type k2_1(adj_1, 4);
    cds::k2_tree_pioneers_type k2_2(adj_2, 4);

    /*auto points = k2_1.get_points();
    std::cout << "K2-1 tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }*/

    /*points = k2_2.get_points();
    std::cout << "K2-2 tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }*/

    cds::k2_tree_pioneers_type k2_r;
    cds::op::sum(k2_r, k2_1, k2_2);
    k2_r.print();

    auto points = k2_r.get_points();
    std::cout << "Resulting tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }



    return 0;
}