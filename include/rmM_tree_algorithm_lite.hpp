//
// Created by adrian on 16/4/25.
//

#ifndef RMM_TREE_ALGORITHM_HPP
#define RMM_TREE_ALGORITHM_HPP

#include <cstdint>
#include <sdsl/bits.hpp>
#include <sdsl/bit_vectors.hpp>

#include <bitmap.hpp>

namespace cds {

    typedef struct {
        int64_t d;
        uint64_t j;
        bool last_bit;
    } block_result;

    /**
    * @param bv Bitvector with LOUDS signatures
    * @param i Index of the LOUDS signature in the bitvector.
    * @param delta Number of open parentheses to skip. Delta has to be at most the number of children of the node [0..4]
    * @param d Relative excess
    * @param limit Limit position to stop the search
    * @return block_result with the excess and the position of the LOUDS signature.
    * The position in the DFUDS representation of the LOUDS signature is always in the lat bit.
    */
    block_result fwdblock_delta(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit);
    block_result fwdblock20_delta(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit);

    /**
     * @param bv Bitvector with LOUDS signatures
     * @param i Index of the LOUDS signature in the bitvector.
     * @param d Relative excess
     * @param limit Limit position to stop the search
     * @param first If first=true, we compute the excess in the signature at bv[i..i+node_length] and then scans
     * to the left. Otherwise, it scans to the left, without checking the first signature.
     * @return block_result with the excess, the position of the LOUDS signature.
     * The last_bit field indicates when the position of the DFUDS representation is in the lat bit.
     */
    block_result bwdblock(const bitmap *bv, uint64_t i, int64_t d, uint64_t limit, bool first = false);

}

#endif //RMM_TREE_ALGORITHM_HPP
