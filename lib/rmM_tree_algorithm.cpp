//
// Created by adrian on 16/4/25.
//

#include <rmM_tree_algorithm.hpp>

namespace cds {
    excess::impl excess::data;

    //Skip delta open parentheses (delta has to be at most the number of children of the node [0..4])
    //When i==0, it skips the fake node (we do not need it for child operation)
    block_result fwdblock_delta(const sdsl::bit_vector &bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
        uint16_t louds;
        block_result result;
        //1. Simulate the scan of the node starting from i with offset delta
        uint64_t w_i = i >> 6;
        uint8_t off = i & 0x3F;
        const uint64_t* word = &(bv.data()[w_i]);
        louds = sdsl::bits::read_int_and_move(word, off, excess::node_length);
        //The minimum of a node in DFUDS is 1 or at the last position
        auto m = std::min(1, excess::data.table[louds].e-delta);
        if(m <= d) {
            //If the excess is in the range, we can return the result
            result.d = d;
            result.j = i;
            return result;
        }
        //2. Chunkwise scan in blocks of 15 bits
        i = i + excess::node_length;
        int64_t d_i = excess::data.table[louds].e-delta;
        uint8_t b_size, prev_off;
        const uint64_t* prev_word;
        b_size = excess::chunk_length;
        bool found = false;
        while(i+b_size-1 < limit) {
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i + excess::data.table[louds].m <= d) {
                found = true;
                break;
            }
            d_i = d_i + excess::data.table[louds].e;
            i += b_size;
        }
        if(!found && i < limit) {
            b_size = limit - i;
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i  + excess::data.table[louds].m <= d) {
                found = true;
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
        while(j < b_size - excess::node_length) {
            louds = sdsl::bits::read_int_and_move(word, off, excess::node_length);
            if(d_i + excess::data.table[louds].m <= d) {
                result.d = d;
                result.j = i + j;
                return result;
            }
            d_i = d_i + excess::data.table[louds].e;
            j += excess::node_length;
        }
        result.d = d;
        result.j = i + j;
        return result;
    }

    //TODO: in this function, works starting from the t-th child
    //TODO: I think this works for the last block, setting t to the number of children (I'm not sure)
    block_result fwdblock(const sdsl::bit_vector &bv, uint64_t i, uint8_t t, int64_t d, uint64_t limit) {
        uint16_t louds;
        block_result result;
        //TODO: if I avoid the case where t=1 I don't need the first step
        //1. Simulate the scan of the node starting from i
        uint64_t w_i = i >> 6;
        uint8_t off = i & 0x3F;
        const uint64_t* word = &(bv.data()[w_i]);
        louds = sdsl::bits::read_int_and_move(word, off, excess::node_length);
        uint8_t delta = sdsl::bits::cnt(louds)-t+1;
        auto m = std::min(1, excess::data.table[louds].e-delta);
        if(m <= d) {
            //If the excess is in the range, we can return the result
            result.d = d;
            result.j = i;
            return result;
        }
        //2. Chunkwise scan in blocks of 15 bits
        i = i +  excess::node_length;
        int64_t d_i = excess::data.table[louds].e-delta;
        uint8_t b_size, prev_off;
        const uint64_t* prev_word;
        b_size = excess::chunk_length;
        bool found = false;
        while(i + b_size < limit) {
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i + excess::data.table[louds].m <= d) {
                found = true;
                break;
            }
            d_i = d_i + excess::data.table[louds].e;
            i += b_size;
        }
        if(!found && i < limit) {
            b_size = i - limit;
            prev_word = word; prev_off = off;
            louds = sdsl::bits::read_int_and_move(word, off, b_size);
            if(d_i  + excess::data.table[louds].m <= d) {
                found = true;
            }else {
                d_i = d_i + excess::data.table[louds].e;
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
        while(j < b_size - excess::node_length) {
            louds = sdsl::bits::read_int_and_move(word, off, excess::node_length);
            if(d_i + excess::data.table[louds].m <= d) {
                result.d = d;
                result.j = i + j;
                return result;
            }
            d_i = d_i + excess::data.table[louds].e;
            j += excess::node_length;
        }
        result.d = d;
        result.j = i + j;
        return result;
    }

    //TODO: should work for the last block
    block_result bwdblock(const sdsl::bit_vector &bv, uint64_t i, int64_t d, uint64_t limit, bool first) {
        uint16_t louds;
        block_result result;

        //1. Simulate the scan of the node starting from i
        uint64_t w_i = i >> 6; //word index
        uint8_t off = i & 0x3F; //ofsset
        const uint64_t* word = &(bv.data()[w_i]); //word
        int64_t d_i = 0;
        if(first) {
            louds = sdsl::bits::read_int(word, off, excess::node_length);
            auto m = std::min(1, -excess::data.table[louds].e+1);
            if(m <= d) {
                //If the excess is in the range, we can return the result
                result.d = d;
                result.j = i;
                result.last_bit = false; //it cannot be the last bit
                return result;
            }
            d_i = -excess::data.table[louds].e;
        }else {
            i = i + excess::node_length; //previous LOUDS signature
            sdsl::bits::move_right(word, off, excess::node_length);
        }

        //int64_t d_i = 0;
        uint8_t b_size = excess::chunk_length; //block size
        //2. Scan in chunks of 15 bits
        bool found = false;
        while(i >= limit+b_size) {
            sdsl::bits::move_left(word, off, b_size);
            louds = sdsl::bits::read_int(word, off,  b_size);
            if(d_i - excess::data.table[louds].e + excess::data.table[louds].m <= d) {
                found = true;
                break;
            }
            d_i = d_i - excess::data.table[louds].e;
            i -= b_size;
        }
        //3. Check the last chunk
        if(!found && i > limit) {
            b_size = i - limit;
            sdsl::bits::move_left(word, off, b_size);
            louds = sdsl::bits::read_int(word, off, b_size);
            if(d_i - excess::data.table[louds].e  + excess::data.table[louds].m <= d) {
                found = true;
            }else {
                d_i = d_i - excess::data.table[louds].e;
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
        uint64_t j = b_size - excess::node_length;
        sdsl::bits::move_right(word, off, j);
        while(j > 0) {
            louds = sdsl::bits::read_int(word, off, excess::node_length);
            if(d_i - excess::data.table[louds].e + excess::data.table[louds].m <= d) {
                result.d = d;
                result.j = i - (b_size - j);
                result.last_bit = (d_i == d);
                return result;
            }
            d_i = d_i - excess::data.table[louds].e;
            j -= excess::node_length;
            sdsl::bits::move_left(word, off, excess::node_length);
        }
        result.d = d;
        result.j = i - b_size;
        result.last_bit = (d_i == d);
        return result;
    }

     //TODO: should work for the last block
    block_result bwdblock_old(const sdsl::bit_vector &bv, uint64_t i, int64_t d, uint64_t limit) {
        uint16_t louds;
        block_result result;

        //1. Simulate the scan of the node starting from i
        i = i - excess::node_length; //previous LOUDS signature
        uint64_t w_i = i >> 6; //word index
        uint8_t off = i & 0x3F; //ofsset
        const uint64_t* word = &(bv.data()[w_i]); //word
        louds = sdsl::bits::read_int(word, off, excess::node_length);
        int64_t d_i = -excess::data.table[louds].e;


        uint8_t b_size = excess::chunk_length; //block size
        //uint8_t b = i - b_size; //position to read block of b_size bits
        w_i = i >> 6;
        off = i & 0x3F; //ofsset of the first block
        word = &(bv.data()[w_i]); //word of the first block
        //2. Scan in chunks of 15 bits
        bool found = false;
        while(i >= limit+b_size) {
            sdsl::bits::move_left(word, off, b_size);
            louds = sdsl::bits::read_int(word, off,  b_size);
            if(d_i - excess::data.table[louds].e + excess::data.table[louds].m <= d) {
                found = true;
                break;
            }
            d_i = d_i - excess::data.table[louds].e;
            i -= b_size;
        }
        //3. Check the last chunk
        if(!found && i > limit) {
            b_size = i - limit;
            sdsl::bits::move_left(word, off, b_size);
            louds = sdsl::bits::read_int(word, off, b_size);
            //excess increases by 1, but the minimum depends on the current value
            // if T[louds].m >= 0 => the minimum is 1
            // otherwise => the minimum is T[louds].m+1
            auto m = std::min(1, excess::data.table[louds].m+1);
            if(d_i - (excess::data.table[louds].e+1)  + m <= d) {
                found = true;
            }
        }

        //4. The excess is not in the block
        if(!found) {
            result.d = d_i;
            result.j = limit;
            return result;
        }

        //5. Find the position of the LOUDS signature with the looked excess
        uint64_t j = b_size - excess::node_length;
        sdsl::bits::move_right(word, off, j);
        while(j > 0) {
            louds = sdsl::bits::read_int(word, off, excess::node_length);
            if(d_i - excess::data.table[louds].e + excess::data.table[louds].m <= d) {
                result.d = d;
                result.j = i - (b_size - j);
                return result;
            }
            d_i = d_i - excess::data.table[louds].e;
            j -= excess::node_length;
            sdsl::bits::move_left(word, off, excess::node_length);
        }
        result.d = d;
        result.j = i - b_size;
        return result;
    }


}