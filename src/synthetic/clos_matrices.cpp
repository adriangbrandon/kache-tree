//
// Created by adrian on 8/5/25.
//
#include <iostream>
#include <chrono>
#include <vector>
#include <k2_tree.hpp>
#include <k2_tree_operations.hpp>

#define NANO_TO_MILLI 1000000.0

int main(int argc, char **argv) {

    std::string base_name = argv[1];

    std::vector<cds::k2_tree<>> m_matrices(20);
    uint64_t space = 0;
    std::cout << "Reading matrices..." << std::flush;

    for (uint i=0; i<m_matrices.size(); i++) {
        std::string file = base_name + "." + std::to_string(i+1) + ".kache";
        std::cout << "[" << file << "]" << std::endl;
        sdsl::load_from_file(m_matrices[i], file);
        space += sdsl::size_in_bytes(m_matrices[i]);
    }
    std::cout << " done. [" << space << " B]" << std::endl;


    cds::k2_tree<> tmp;
    uint64_t sum = 0;

    std::cout << "Clos..." << std::flush;
    sum = 0;
    auto t1 = std::chrono::high_resolution_clock::now();
    for(uint i = 0; i < 20; ++i){
        cds::op::clos(tmp, m_matrices[i], 0);
        sum += tmp.get_elems();
        sdsl::util::clear(tmp);
    }
    auto t2 =  std::chrono::high_resolution_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(t2-t1).count();
    std::cerr << ms << std::endl;
    std::cout << " done. [" << sum << "]" << std::endl;


}