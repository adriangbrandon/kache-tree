//
// Created by adrian on 20/4/25.
//

#include <k2_tree.hpp>

int main() {

    std::vector<std::vector<int64_t>> adjacency_lists = {
            {0, 2},
            {0, 3},
            {2},
            {},
            {7},
            {},
            {7},
            {0,1}
    };

    cds::k2_tree<> k2(adjacency_lists, 4);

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
    }

    /*for(uint64_t i = 25; i < 30; ++i) {
        std::cout << "Node: " << i << std::endl;
        std::cout << "Parent: " << k2.parent(i) << std::endl;
    }*/




    return 0;
}