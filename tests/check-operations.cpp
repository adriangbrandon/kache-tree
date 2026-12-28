// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

// Compares every operation with a naive implementation on random matrices.
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <vector>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

typedef std::vector<std::vector<bool>> matrix;
typedef std::set<std::pair<uint32_t, uint32_t>> points;

std::mt19937 rng(42);

matrix random_matrix(uint32_t n, double density) {
    matrix m(n, std::vector<bool>(n, false));
    for (uint64_t i = 0; i < (uint64_t) (density * n * n); ++i) m[rng() % n][rng() % n] = true;
    return m;
}

template<class Tree>
Tree build(const matrix &m, uint64_t b) {
    std::vector<std::vector<int64_t>> rows(m.size());
    for (size_t i = 0; i < m.size(); ++i)
        for (size_t j = 0; j < m.size(); ++j)
            if (m[i][j]) rows[i].push_back(j);
    return Tree(rows, b);
}

matrix naive_mult(const matrix &a, const matrix &b) {
    size_t n = a.size();
    matrix r(n, std::vector<bool>(n, false));
    for (size_t i = 0; i < n; ++i)
        for (size_t k = 0; k < n; ++k)
            if (a[i][k])
                for (size_t j = 0; j < n; ++j)
                    if (b[k][j]) r[i][j] = true;
    return r;
}

matrix naive_closure(matrix r) {
    size_t n = r.size();
    for (size_t k = 0; k < n; ++k)
        for (size_t i = 0; i < n; ++i)
            if (r[i][k])
                for (size_t j = 0; j < n; ++j)
                    if (r[k][j]) r[i][j] = true;
    return r;
}

template<class Tree>
void check(const std::string &name, Tree &t, const matrix &expected) {
    points e;
    for (uint32_t i = 0; i < expected.size(); ++i)
        for (uint32_t j = 0; j < expected.size(); ++j)
            if (expected[i][j]) e.emplace(i, j);
    auto v = t.get_points();
    if (points(v.begin(), v.end()) != e || v.size() != e.size() || t.get_elems() != e.size()) {
        std::cerr << "FAILED " << name << ": n=" << expected.size() << " b=" << t.b << " expected "
                  << e.size() << " ones, got " << v.size() << " (get_elems=" << t.get_elems() << ")" << std::endl;
        std::exit(1);
    }
}

// Expected results, shared by all the block sizes
struct expected_results {
    matrix a, c, ac, aca, closure;

    expected_results(uint32_t n, double da, double db)
        : a(random_matrix(n, da)), c(random_matrix(n, db)),
          ac(naive_mult(a, c)), aca(naive_mult(ac, a)), closure(naive_closure(a)) {}
};

template<class Tree>
void run(const expected_results &e, uint64_t b) {
    const matrix &a = e.a, &c = e.c;
    const uint32_t n = a.size();
    Tree ta = build<Tree>(a, b), tc = build<Tree>(c, b), r;
    check("build", ta, a);

    cds::op::mult(r, ta, tc);
    check("mult", r, e.ac);
    cds::op::mult(r, r, ta); // the result is a valid operand, also when it is empty
    check("mult (chained)", r, e.aca);

    matrix s = a, i = a;
    std::vector<double> x(n), y, z(n, 0.0);
    for (uint32_t k = 0; k < n; ++k) x[k] = k + 1;
    for (uint32_t k = 0; k < n; ++k)
        for (uint32_t j = 0; j < n; ++j) {
            s[k][j] = a[k][j] || c[k][j];
            i[k][j] = a[k][j] && c[k][j];
            if (a[k][j]) z[k] += x[j];
        }
    cds::op::sum(r, ta, tc);
    check("sum", r, s);
    cds::op::op_and(r, ta, tc);
    check("and", r, i);
    cds::op::mult_vec(y, ta, x);
    if (y != z) { std::cerr << "FAILED mult_vec: n=" << n << std::endl; std::exit(1); }

    cds::op::clos(r, ta, true);
    check("clos", r, e.closure);
    cds::op::clos0(r, ta, true);
    check("clos0", r, e.closure);

    std::stringstream file;
    ta.serialize(file);
    r.load(file);
    check("load", r, a);
    Tree copy(tc);
    { Tree other = build<Tree>(a, b); copy = other; } // the copy must outlive the original
    cds::op::mult(r, copy, tc);
    check("mult (copy)", r, e.ac);
}

template<class RmM>
void check_all(const std::vector<uint32_t> &sizes) {
    const double densities[] = {0, 0.001, 0.01, 0.1, 0.5};
    const uint64_t blocks[] = {4, 8, 128, 512};
    for (uint32_t n : sizes)
        for (double da : densities)
            for (double db : densities) {
                expected_results e(n, da, db);
                for (uint64_t b : blocks) run<cds::kache_tree<RmM>>(e, b);
            }
}

// Usage: check-operations [co|lite] [size]
int main(int argc, char **argv) {
    std::vector<uint32_t> sizes = {1, 2, 5, 8, 16, 60, 100, 128, 200};
    const std::string rmm = argc > 1 ? argv[1] : "";
    if (argc > 2) sizes.assign(1, std::atoi(argv[2]));
    if (rmm != "lite") check_all<cds::rmM_tree_lite_co>(sizes);
    if (rmm != "co") check_all<cds::rmM_tree_lite>(sizes);
    std::cout << "All the operations are correct" << std::endl;
    return 0;
}
