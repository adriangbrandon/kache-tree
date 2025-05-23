//
// Created by adrian on 16/4/25.
//

#include <tables.hpp>
#include <rmM_tree_algorithm_lite.hpp>

namespace cds {
    excess_lite::impl excess_lite::data;
    excess_20_lite::impl excess_20_lite::data;
   // pioneer_info::impl pioneer_info::data;

    /**
     * @param bv Bitvector with LOUDS signatures
     * @param i Index of the LOUDS signature in the bitvector.
     * @param delta Number of open parentheses to skip. Delta has to be at most the number of children of the node [0..4]
     * @param d Relative excess
     * @param limit Limit position to stop the search
     * @return block_result with the excess and the position of the LOUDS signature.
     * The position in the DFUDS representation of the LOUDS signature is always in the lat bit.
     */
    block_result  fwdblock_delta(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
        uint16_t louds;
        block_result result;
        result.last_bit = true;
        //1. Simulate the scan of the node starting from i with offset delta
        uint64_t w_i = i >> 6;
        uint8_t off = i & 0x3F;
        const uint64_t* word = &(bv->data()[w_i]);
        louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
        //The minimum of a node in DFUDS is 1 or at the last position
        auto m = std::min(1, excess_lite::data.table[louds].e-delta);
        if(m <= d) {
            //If the excess is in the range, we can return the result
            result.d = d;
            result.j = i;
            return result;
        }
        //2. Chunkwise scan in blocks of 15 bits
        i = i + excess_lite::node_length;
        int64_t d_i = excess_lite::data.table[louds].e-delta;
        uint8_t b_size, prev_off;
        const uint64_t* prev_word;
        b_size = excess_lite::chunk_length;
        bool found = false;
        while(i+b_size-1 < limit) {
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i + excess_lite::data.table[louds].m <= d) {
                found = true;
                break;
            }
            d_i = d_i + excess_lite::data.table[louds].e;
            i += b_size;
        }
        if(!found && i < limit) {
            b_size = limit - i;
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i  + excess_lite::data.table[louds].m <= d) {
                found = true;
            }else {
                d_i = d_i + excess_lite::data.table[louds].e;
            }
        }
        //3. The excess is not in the block
        if(!found) {
            result.d = d_i;
            result.j = limit;
            return result;
        }
        //4. Find the position of the LOUDS signature with the looked excess
        word = prev_word; off = prev_off;
        uint64_t j = 0;
        while(j < b_size - excess_lite::node_length) {
            louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
            if(d_i + excess_lite::data.table[louds].m <= d) {
                result.d = d;
                result.j = i + j;
                return result;
            }
            d_i = d_i + excess_lite::data.table[louds].e;
            j += excess_lite::node_length;
        }
        result.d = d;
        result.j = i + j;
        return result;
    }

    block_result fwdblock20_delta(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
        uint32_t louds;
        block_result result;
        result.last_bit = true;
        //1. Simulate the scan of the node starting from i with offset delta
        uint64_t w_i = i >> 6;
        uint8_t off = i & 0x3F;
        const uint64_t* word = &(bv->data()[w_i]);
        louds = sdsl::bits::read_int_and_move(word, off, excess_20_lite::node_length);
        //The minimum of a node in DFUDS is 1 or at the last position
        auto m = std::min(1, excess_20_lite::data.table[louds].e-delta);
        if(m <= d) {
            //If the excess is in the range, we can return the result
            result.d = d;
            result.j = i;
            return result;
        }
        //2. Chunkwise scan in blocks of 15 bits
        i = i + excess_20_lite::node_length;
        int64_t d_i = excess_20_lite::data.table[louds].e-delta;
        uint8_t b_size, prev_off;
        const uint64_t* prev_word;
        b_size = excess_20_lite::chunk_length;
        bool found = false;
        while(i+b_size-1 < limit) {
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i + excess_20_lite::data.table[louds].m <= d) {
                found = true;
                break;
            }
            d_i = d_i + excess_20_lite::data.table[louds].e;
            i += b_size;
        }
        if(!found && i < limit) {
            b_size = limit - i;
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i  + excess_20_lite::data.table[louds].m <= d) {
                found = true;
            }else {
                d_i = d_i + excess_20_lite::data.table[louds].e;
            }
        }
        //3. The excess is not in the block
        if(!found) {
            result.d = d_i;
            result.j = limit;
            return result;
        }
        //4. Find the position of the LOUDS signature with the looked excess
        word = prev_word; off = prev_off;
        uint64_t j = 0;
        while(j < b_size - excess_20_lite::node_length) {
            louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
            if(d_i + excess_20_lite::data.table[louds].m <= d) {
                result.d = d;
                result.j = i + j;
                return result;
            }
            d_i = d_i + excess_20_lite::data.table[louds].e;
            j += excess_20_lite::node_length;
        }
        result.d = d;
        result.j = i + j;
        return result;
    }


    /**
     * @param bv Bitvector with LOUDS signatures
     * @param i Index of the LOUDS signature in the bitvector.
     * @param d Relative excess
     * @param limit Limit position to stop the search
     * @param first If first=true, we compute the excess in the signature at bv[i..i+node_length] and then scans
     * from i to the left. Otherwise, it scans to the left, without checking the first signature.
     * @return block_result with the excess, the position of the LOUDS signature.
     * The last_bit field indicates when the position of the DFUDS representation is in the lat bit.
     */
    block_result bwdblock(const bitmap* bv, uint64_t i, int64_t d, uint64_t limit, bool first) {
        uint16_t louds;
        block_result result;

        //1. Simulate the scan of the node starting from i
        uint64_t w_i = i >> 6; //word index
        uint8_t off = i & 0x3F; //ofsset
        const uint64_t* word = &(bv->data()[w_i]); //word
        int64_t d_i = 0;
        if(first) {
            louds = sdsl::bits::read_int(word, off, excess_lite::node_length);
            auto m = std::min(1, -excess_lite::data.table[louds].e+1);
            if(m <= d) {
                //If the excess is in the range, we can return the result
                result.d = d;
                result.j = i;
                result.last_bit = false; //it cannot be the last bit
                return result;
            }
            d_i = -excess_lite::data.table[louds].e;
        }

        //int64_t d_i = 0;
        uint8_t b_size = excess_lite::chunk_length; //block size
        //2. Scan in chunks of 15 bits
        bool found = false;
        while(i >= limit+b_size) {
            sdsl::bits::move_left(word, off, b_size);
            louds = sdsl::bits::read_int(word, off,  b_size);
            if(d_i - excess_lite::data.table[louds].e + excess_lite::data.table[louds].m <= d) {
                found = true;
                break;
            }
            d_i = d_i - excess_lite::data.table[louds].e;
            i -= b_size;
        }
        //3. Check the last chunk
        if(!found && i > limit) {
            b_size = i - limit;
            sdsl::bits::move_left(word, off, b_size);
            louds = sdsl::bits::read_int(word, off, b_size);
            if(d_i - excess_lite::data.table[louds].e  + excess_lite::data.table[louds].m <= d) {
                found = true;
            }else {
                d_i = d_i - excess_lite::data.table[louds].e;
            }
        }

        //4. The excess is not in the block
        if(!found) {
            result.d = d_i;
            result.j = limit;
            result.last_bit = false;
            return result;
        }

        //5. Find the position of the LOUDS signature with the looked excess
        uint64_t j = b_size - excess_lite::node_length;
        sdsl::bits::move_right(word, off, j);
        while(j > 0) {
            louds = sdsl::bits::read_int(word, off, excess_lite::node_length);
            if(d_i - excess_lite::data.table[louds].e + excess_lite::data.table[louds].m <= d) {
                result.d = d;
                result.j = i - (b_size - j);
                result.last_bit = (d_i == d);
                return result;
            }
            d_i = d_i - excess_lite::data.table[louds].e;
            j -= excess_lite::node_length;
            sdsl::bits::move_left(word, off, excess_lite::node_length);
        }
        result.d = d;
        result.j = i - b_size;
        result.last_bit = (d_i == d);
        return result;
    }


}