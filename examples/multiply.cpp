// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

// Boolean product of two small matrices.
#include <iostream>
#include <vector>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

int main() {
    // Adjacency lists: row i contains the columns with a one
    std::vector<std::vector<int64_t>> rows_a = {{1, 3}, {2}, {}, {0}};
    std::vector<std::vector<int64_t>> rows_b = {{0}, {2}, {3}, {1, 2}};

    const uint64_t b = 512; // block size: larger = less space, slower navigation
    cds::kache_tree<> A(rows_a, b), B(rows_b, b), C;

    cds::op::mult(C, A, B);

    std::cout << "A x B has " << C.get_elems() << " ones:" << std::endl;
    for (const auto &p : C.get_points()) {
        std::cout << "  (" << p.first << ", " << p.second << ")" << std::endl;
    }
    return 0;
}
