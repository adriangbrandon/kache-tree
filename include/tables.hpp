// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 12/5/25.
//

#ifndef TABLES_HPP
#define TABLES_HPP

#include <algorithm>
#include <cstdint>
#include <sdsl/bits.hpp>
#include <vector>

namespace cds {

    static std::vector<uint8_t> mult_col = {6, 24, 6, 24};
    static std::vector<uint8_t> mult_row = {10, 10, 20, 20};
    struct excess {

        typedef struct {
            int8_t e;
            int8_t m;
            int8_t M;
            uint8_t n;
            uint8_t elems;
        } excess_info;
        static constexpr uint16_t size = 1ULL<<15;
        static constexpr uint8_t  max_nodes = 3;
        static constexpr uint8_t  node_length = 5;
        static constexpr uint8_t  chunk_length = 15;

        static struct impl {
            //Given three LOUDS signatures, this table contains the following information.
            //* e: the excess of the LOUDS signatures
            //* m: the minimum excess in the LOUDS signature
            //* M: the maximum excess in the LOUDS signature
            //* n: the number of minimum excesses in the LOUDS signature


            excess_info table[size];


            impl() {
                //Just with one node
                int8_t e, m, M;
                uint8_t n, elems;
                for (uint16_t i = 1; i < 32; ++i) {
                    if (i & 0x1) {
                        //Leaf
                        uint8_t ones = sdsl::bits::cnt(i) - 1;
                        e = -1;
                        m = -1;
                        M = ones;
                        n = 1;
                        elems = ones;
                    } else {
                        //Internal node
                        uint8_t ones = sdsl::bits::cnt(i);
                        e = ones - 1;
                        m = (e > 0) ? 1 : 0;
                        M = ones;
                        n = (ones == 2) ? 2 : 1;
                        elems = 0;
                    }
                    table[i].e = e;
                    table[i].m = m;
                    table[i].M = M;
                    table[i].n = n;
                    table[i].elems = elems;
                };

                uint16_t sign;
                for (uint16_t i = 1; i < 32; ++i) {
                    for (uint16_t j = 1; j < 32; ++j) {
                        sign = (i << 5) | j;
                        table[sign].e = table[i].e + table[j].e;
                        table[sign].M = std::max((int8_t) (table[i].M + table[j].e), table[j].M);
                        table[sign].elems = table[i].elems + table[j].elems;
                        int8_t min_i = table[i].m + table[j].e;
                        int8_t min_j = table[j].m;
                        if (min_i == min_j) {
                            table[sign].m = min_i;
                            table[sign].n = table[i].n + table[j].n;
                        } else if (min_i < min_j) {
                            table[sign].m = min_i;
                            table[sign].n = table[i].n;
                        } else {
                            table[sign].m = min_j;
                            table[sign].n = table[j].n;
                        }
                    };
                };

                uint16_t sign_1;
                for (uint16_t i = 1; i < 32; ++i) {
                    for (uint16_t j = 1; j < 32; ++j) {
                        for (uint16_t k = 1; k < 32; ++k) {
                            sign_1 = (i << 5) | j;
                            sign = ((sign_1 << 5) | k);
                            table[sign].e = table[sign_1].e + table[k].e;
                            table[sign].M = std::max((int8_t) (table[sign_1].M + table[k].e), table[k].M);
                            table[sign].elems = table[sign_1].elems + table[k].elems;
                            int8_t min_i = table[sign_1].m + table[k].e;
                            int8_t min_j = table[k].m;
                            if (min_i == min_j) {
                                table[sign].m = min_i;
                                table[sign].n = table[sign_1].n + table[k].n;
                            } else if (min_i < min_j) {
                                table[sign].m = min_i;
                                table[sign].n = table[sign_1].n;
                            } else {
                                table[sign].m = min_j;
                                table[sign].n = table[k].n;
                            }
                        };
                    };
                };
            }
        } data;
    };

    struct excess_lite {

        typedef struct {
            int8_t e;
            int8_t m;
            uint8_t elems; //number of elements
        } excess_info;
        static constexpr uint16_t size = 1ULL<<15;
        static constexpr uint8_t  max_nodes = 3;
        static constexpr uint8_t  node_length = 5;
        static constexpr uint8_t  chunk_length = 15;

        static struct impl {
            //Given three LOUDS signatures, this table contains the following information.
            //* e: the excess of the LOUDS signatures
            //* m: the minimum excess in the LOUDS signature
            //* M: the maximum excess in the LOUDS signature
            //* n: the number of minimum excesses in the LOUDS signature


            excess_info table[size];


            impl() {
                //Just with one node
                int8_t e, m;
                uint8_t elems;
                for (uint16_t i = 1; i < 32; ++i) {
                    if (i & 0x1) {
                        //Leaf
                        elems = sdsl::bits::cnt(i) - 1;
                        e = -1;
                        m = -1;
                    } else {
                        //Internal node
                        uint8_t ones = sdsl::bits::cnt(i);
                        e = ones - 1;
                        m = (e > 0) ? 1 : 0;
                        elems = 0;
                    }
                    table[i].e = e;
                    table[i].m = m;
                    table[i].elems = elems;
                };

                uint16_t sign;
                for (uint16_t i = 1; i < 32; ++i) {
                    for (uint16_t j = 1; j < 32; ++j) {
                        sign = (i << 5) | j;
                        table[sign].e = table[i].e + table[j].e;
                        table[sign].m = std::min((int8_t) (table[i].m + table[j].e), table[j].m);
                        table[sign].elems = table[i].elems + table[j].elems;
                    };
                };

                uint16_t sign_1;
                for (uint16_t i = 1; i < 32; ++i) {
                    for (uint16_t j = 1; j < 32; ++j) {
                        for (uint16_t k = 1; k < 32; ++k) {
                            sign_1 = (i << 5) | j;
                            sign = ((sign_1 << 5) | k);
                            table[sign].e = table[sign_1].e + table[k].e;
                            table[sign].m = std::min((int8_t) (table[sign_1].m + table[k].e), table[k].m);
                            table[sign].elems = table[sign_1].elems + table[k].elems;
                        };
                    };
                };
            }
        } data;
    };

}

#endif //TABLES_HPP
