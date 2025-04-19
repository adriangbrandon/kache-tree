//
// Created by adrian on 16/4/25.
//

#ifndef RMM_TREE_ALGORITHM_HPP
#define RMM_TREE_ALGORITHM_HPP

#include <cstdint>
#include <sdsl/bits.hpp>
#include <sdsl/bit_vectors.hpp>

namespace cds {

    struct excess {

        typedef struct {
            int8_t e;
            int8_t m;
            int8_t M;
            uint8_t n;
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
                uint8_t n;
                for(uint16_t i = 1; i < 32; ++i){
                    if(i & 0x1){ //Leaf
                        uint8_t ones = sdsl::bits::cnt(i)-1;
                        e = -1; m = -1; M = ones; n = 1;
                    }else{ //Internal node
                        uint8_t ones = sdsl::bits::cnt(i);
                        e = ones-1; m = (ones>0) ? 1 : 0; M = ones; n = (ones==2) ? 2 : 1;
                    }
                    table[i].e = e;
                    table[i].m = m;
                    table[i].M = M;
                    table[i].n = n;
                };

                uint16_t sign;
                for(uint16_t i = 1; i < 32; ++i){
                    for(uint16_t j = 1; j < 32; ++j){
                        sign = (i << 5) | j;
                        table[sign].e = table[i].e + table[j].e;
                        table[sign].M = std::max((int8_t) (table[i].M + table[j].e), table[j].M);
                        int8_t min_i = table[i].m + table[j].e;
                        int8_t min_j = table[j].m;
                        if(min_i == min_j) {
                            table[sign].m = min_i;
                            table[sign].n = table[i].n + table[j].n;
                        }else if (min_i < min_j) {
                            table[sign].m = min_i;
                            table[sign].n = table[i].n;
                        }else {
                            table[sign].m = min_j;
                            table[sign].n = table[j].n;
                        }
                    };
                };

               uint16_t sign_1;
               for(uint16_t i = 1; i < 32; ++i){
                   for(uint16_t j = 1; j < 32; ++j){
                       for(uint16_t k = 1; k < 32; ++k) {
                           sign_1 = (i << 5) | j;
                           sign = ((sign_1 << 5) | k);
                           table[sign].e = table[sign_1].e + table[k].e;
                           table[sign].M = std::max((int8_t) (table[sign_1].M + table[k].e), table[k].M);
                           int8_t min_i = table[sign_1].m + table[k].e;
                           int8_t min_j = table[k].m;
                           if(min_i == min_j) {
                               table[sign].m = min_i;
                               table[sign].n = table[sign_1].n + table[k].n;
                           }else if (min_i < min_j) {
                               table[sign].m = min_i;
                               table[sign].n = table[sign_1].n;
                           }else {
                               table[sign].m = min_j;
                               table[sign].n = table[k].n;
                           }
                       };
                   };
               };



            }
       } data;
    };

    typedef struct {
        int64_t d;
        uint64_t j;
        bool last_bit;
    } block_result;


    block_result fwdblock_delta(const sdsl::bit_vector &bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit);

    /**
     *
     * @param bv An input bitvector with LOUDS signatures
     * @param i The index of the LOUDS signature in the bitvector
     * @param t The t-th open parentheses of the DFUDS representation (starts in 0)
     * @param d The desired excess (d < 0)
     * @param limit The limit of the search
     * @return
     */
    block_result fwdblock(const sdsl::bit_vector &bv, uint64_t i, uint8_t t, int64_t d, uint64_t limit);

    /**
     *
     * @param bv An input bitvector with LOUDS signatures
     * @param i The index of the LOUDS signature in the bitvector
     * @param d The desired excess (d <= 0)
     * @param limit The limit of the search
     * @return
     */
    block_result bwdblock(const sdsl::bit_vector &bv, uint64_t i, int64_t d, uint64_t limit, bool first = false);

}

#endif //RMM_TREE_ALGORITHM_HPP
