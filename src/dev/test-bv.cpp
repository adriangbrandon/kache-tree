// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

#include <iostream>
#include <rmM_tree_algorithm_lite.hpp>
#include <rmM_tree_lite.hpp>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

int main() {

    sdsl::bit_vector bv;
    bv = sdsl::bit_vector (50);
    //cds::bitmap bv(50);
    //for(uint32_t i = 0; i < 50; ++i) {
    //    bv[i] = 0;
    //}
    bv[0] = 1;
    bv[1] = 1; bv[2] = 1;
    bv[6] = 1; bv[7]=1; bv[9]=1; bv[12] = 1; bv[13] = 1;
    bv[15] = 1; bv[18] = 1; bv[19] = 1; bv[20] = 1;
    bv[22] = 1; bv[23] = 1; bv[24] = 1; bv[28] = 1;
    bv[30] = 1; bv[31] = 1; bv[33] = 1; bv[37] = 1;
    bv[39] = 1; bv[40] = 1, bv[41] = 1; bv[45] = 1;
    bv[46] = 1; bv[49] = 1;

    std::cout << bv << std::endl;

    //Soporte para rank_1 -- a partir del bit_vector bv
    sdsl::rank_support_v<1> rbv(&bv);
    //forma 2
    // sdsl::rank_support_v<1> rbv ;  rbv = sdsl::rank_support_v<1> (&bv);

    std::cout << " rank_1 at pos 0 is: " << rbv.rank(0) << std::endl;
    std::cout << " rank_1 at pos 4 is: " << rbv.rank(4) << std::endl;
    std::cout << " rank_1 at pos 6 is: " << rbv.rank(6) << std::endl;
    std::cout << " rank_1 at pos 7 is: " << rbv.rank(7) << std::endl;
    std::cout << " rank_1 at pos 8 is: " << rbv.rank(8) << std::endl;
    std::cout << " rank_1 at pos 9 is: " << rbv.rank(9) << std::endl;

    // Soporte para select 1 -- a partir del bit_vector bv
    //forma 1 --
    // sdsl::select_support_mcl<1> sbv (&bv);

    //forma 2 --
     sdsl::select_support_mcl<1> sbv;   sbv = sdsl::select_support_mcl<1> (&bv);

    std::cout << " select_1 (1) is: " << sbv.select(1) << std::endl;
    std::cout << " select_1 (2) is: " << sbv.select(2) << std::endl;
    std::cout << " select_1 (3) is: " << sbv.select(3) << std::endl;


    //forma 3 --
    //sdsl::select_support_mcl<1> sbv;    sdsl::util::init_support(sbv, &bv);    //<-- fijarse en cltj, de que Adrián usa esta "init_support" en constructor
    std::cout << " select_1 (6) is: " << sbv.select(6) << std::endl;           //<-- y usa esta en load
                                                                                 // y en copy y move-operator,
                                                                                 // asigna o.m_select0 y llama a m_select0.set_vector (&m_bv) para poner la
                                                                                 // referencia en el m_select0 destino
                                                                                 //ver también cómo los serializa, y carga.
                                                                                 // + INFO: https://github.com/adriangbrandon/cltj/blob/master/include/trie/cltj_compact_trie.hpp

    //sdsl::util::init_support(sbv, &bv);

std::cout << "Prueba de bits hi" << std::endl;
    std::cout << 0<<  " bits.hi = " << sdsl::bits::hi(0) << std::endl;
    std::cout << 1<<  " bits.hi = " << sdsl::bits::hi(1) << std::endl;
    std::cout << 2<<  " bits.hi = " << sdsl::bits::hi(2) << std::endl;
    std::cout << 3<<  " bits.hi = " << sdsl::bits::hi(3) << std::endl;
    std::cout << 4<<  " bits.hi = " << sdsl::bits::hi(4) << std::endl;
    std::cout << 5<<  " bits.hi = " << sdsl::bits::hi(5) << std::endl;
    std::cout << 6<<  " bits.hi = " << sdsl::bits::hi(6) << std::endl;
    std::cout << 7<<  " bits.hi = " << sdsl::bits::hi(7) << std::endl;
    std::cout << 8<<  " bits.hi = " << sdsl::bits::hi(8) << std::endl;

    std::cout << 15<< " bits.hi = " <<  sdsl::bits::hi(15) << std::endl;
    std::cout << 16<< " bits.hi = " <<  sdsl::bits::hi(16) << std::endl;

    uint64_t x = 2;
    std::cout << ((x&0x1) == 0) << std::endl;
    std::cout << ((x&0x1) == 1) << std::endl;


    return 0;
}
