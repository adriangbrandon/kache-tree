//
// Created by adrian on 27/4/25.
//

#include <k2_tree.hpp>
#include <k2_tree_operations.hpp>

int main() {

    std::vector<std::vector<int64_t>> adj_1 = {
        {3},
        {0},
        {3,4,6},
        {2},
        {},
        {1},
        {5,7},
        {1,3,5}
    };

    std::vector<std::vector<int64_t>> adj_2 = {
        {1,4},
        {},
        {1},
        {1,2,6},
        {2,3,6},
        {5,7},
        {3},
        {}
    };

    cds::k2_tree<> k2_1(adj_1, 8);
    cds::k2_tree<> k2_2(adj_2, 8);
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

    cds::k2_tree<> k2_r;
    cds::op::mult4(k2_r, k2_1, k2_2);
    k2_r.print();

    auto points = k2_r.get_points();
    std::cout << "Resulting tree points:" << std::endl;
    for(auto & p : points) {
        std::cout << "Point: (" << p.first << ", " << p.second << ")" << std::endl;
    }



    return 0;
}