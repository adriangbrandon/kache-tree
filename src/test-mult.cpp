//
// Created by adrian on 27/4/25.
//

#include <k2_tree.hpp>
#include <k2_tree_operations.hpp>

int main() {

    std::vector<std::vector<int64_t>> adj_1 = {
        {},
        {},
        {},
        {},
        {},
        {},
        {7},
        {1}
    };

    std::vector<std::vector<int64_t>> adj_2 = {
        {},
        {},
        {},
        {1},
        {2},
        {},
        {},
        {}
    };

    cds::k2_tree_pioneers_type k2_1(adj_1, 8);
    cds::k2_tree_pioneers_type k2_2(adj_2, 8);
    k2_1.print(); k2_2.print();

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
    cds::op::mult5(k2_r, k2_1, k2_2);
    k2_r.print();

    auto points = k2_r.get_points();
    std::cout << "Resulting tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }



    return 0;
}