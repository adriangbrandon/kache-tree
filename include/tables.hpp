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
                        m = (ones > 0) ? 1 : 0;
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
                        m = (ones > 0) ? 1 : 0;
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

    struct excess_20_lite {

        typedef struct {
            int8_t e;
            int8_t m;
            uint32_t elems; //number of elements
        } excess_info;
        static constexpr uint32_t size = 1ULL<<20;
        static constexpr uint8_t  max_nodes = 4;
        static constexpr uint8_t  node_length = 5;
        static constexpr uint8_t  chunk_length = 20;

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
                        m = (ones > 0) ? 1 : 0;
                        elems = 0;
                    }
                    table[i].e = e;
                    table[i].m = m;
                    table[i].elems = elems;
                };

                uint32_t sign;
                for (uint32_t i = 1; i < 32; ++i) {
                    for (uint32_t j = 1; j < 32; ++j) {
                        sign = (i << 5) | j;
                        table[sign].e = table[i].e + table[j].e;
                        table[sign].m = std::min((int8_t) (table[i].m + table[j].e), table[j].m);
                        table[sign].elems = table[i].elems + table[j].elems;
                    };
                };

                uint32_t sign_1;
                for (uint32_t i = 1; i < 32; ++i) {
                    for (uint32_t j = 1; j < 32; ++j) {
                        for (uint32_t k = 1; k < 32; ++k) {
                            sign_1 = (i << 5) | j;
                            sign = ((sign_1 << 5) | k);
                            table[sign].e = table[sign_1].e + table[k].e;
                            table[sign].m = std::min((int8_t) (table[sign_1].m + table[k].e), table[k].m);
                            table[sign].elems = table[sign_1].elems + table[k].elems;
                        };
                    };
                };

                for (uint32_t i = 1; i < 32; ++i) {
                    for (uint32_t j = 1; j < 32; ++j) {
                        for (uint32_t k = 1; k < 32; ++k) {
                            for (uint32_t v = 1; v < 32; ++v) {
                                sign_1 = (i << 10) | (j << 5) | k;
                                sign = ((sign_1 << 5) | v);
                                table[sign].e = table[sign_1].e + table[v].e;
                                table[sign].m = std::min((int8_t) (table[sign_1].m + table[v].e), table[v].m);
                                table[sign].elems = table[sign_1].elems + table[v].elems;
                            };
                        };
                    };
                };
            }
        } data;
    };

    /*struct pioneer_info {
        static constexpr uint8_t  max_nodes = 3;
        static constexpr uint8_t  node_length = 5;
        static constexpr uint8_t  chunk_length = 15;
        static constexpr uint16_t size = 1ULL<<chunk_length;

        typedef struct {
            int8_t e;
            uint8_t pio; //node pioneer in a block of 3, 2, 1 nodes. If 0, there is no pioneer
        } excess_info;

        static struct impl {
            //Given three LOUDS signatures, this table contains the following information.
            //* e: the excess of the LOUDS signatures
            //* m: the minimum excess in the LOUDS signature
            //* M: the maximum excess in the LOUDS signature
            //* n: the number of minimum excesses in the LOUDS signature


            excess_info table[size];


            impl() {
                //Just with one node
                int8_t e;
                uint8_t pio;
                for (uint16_t i = 1; i < 32; ++i) {
                    if (i & 0x1) {
                        //Leaf
                        e = -1;
                        pio = 0; //in a leaf, there is no pioneer
                    } else {
                        //Internal node
                        uint8_t ones = sdsl::bits::cnt(i);
                        e = ones - 1;
                        //in an internal node, there is a pioneer if it contains more than one child
                        pio = (ones > 1) ? 1 : 0;
                    }
                    table[i].e = e;
                    table[i].pio = pio;
                };

                uint16_t sign;
                for (uint16_t i = 1; i < 32; ++i) {
                    for (uint16_t j = 1; j < 32; ++j) {
                        sign = (i << 5) | j;
                        table[sign].e = table[i].e + table[j].e;
                        if (table[sign].e <= 0) {
                            table[sign].pio = 0;
                        }else {
                            if (!table[i].pio) {
                                table[sign].pio = 2;
                            }else {
                                table[sign].pio = 1;
                            }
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
                            if (table[sign].e <= 0) {
                                table[sign].pio = 0;
                            }else {
                                if (!table[i].pio) {
                                    table[sign].pio = 3;
                                }else {
                                    table[sign].pio = table[sign_1].pio;
                                }
                            }
                        };
                    };
                };
            }
        } data;
    };*/


}

#endif //TABLES_HPP
