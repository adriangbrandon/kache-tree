//
// Created by adrian on 23/4/25.
//

#ifndef K2_TREE_OPERATIONS_HPP
#define K2_TREE_OPERATIONS_HPP

#include <bitmap.hpp>
#include <array.hpp>
#include <array>
#include <k2_tree.hpp>
#include <rmM_tree_algorithm_lite.hpp>

#define VERBOSE 0

namespace cds {
    class op {
    private:
        static uint8_t read_louds(const bitmap &bv, uint64_t v) {
            return sdsl::bits::read_int(bv.data() + (v >> 6), v & 0x3F, 5);
        }


        static void add_sign(bitmap &r, uint64_t i, uint8_t sign) {
            sdsl::bits::write_int(r.data() + (i >> 6), sign, i & 0x3F, 5);
        }


        static void copy_subtree(bitmap &tgt, uint64_t &p_tgt, const bitmap &src, uint64_t &p_src) {
            auto br = cds::fwdblock_delta(&src, p_src, 0, -1, src.size()); //the position is br.j
            auto e_src = br.j + 5; //is the last position + 1
            tgt.copy_bits(p_tgt, src, p_src, e_src - p_src);
            /*for(uint64_t i = p_src; i < e_src; ++i) {
                std::cout << (src[i] ? "1" : "0");
            }
            std::cout << std::endl;
            std::cout << "total_bits=" << e_src-p_src << std::endl;*/
            p_tgt += e_src - p_src;
            p_src = e_src;
        }

/**********************************************************************************************************************/
//#define MAXBUFF (500000L)
        static uint64_t  fwdblock_delta_FARI(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
            uint16_t louds;
            //block_result result;
            //result.last_bit = true;
            //1. Simulate the scan of the node starting from i with offset delta
            uint64_t w_i = i >> 6;
            uint8_t off = i & 0x3F;
            const uint64_t* word = &(bv->data()[w_i]);


             //* ESTO SE PUEDE PONER PARA MIRAR PRIMERO LA SIGUIENTE SIGNATURA, PERO REALMENTE NO ES NECESARIO.
             //* SÓLO MEJORARÍA EN EL ÚLTIMO NIVEL...
             //*
            //1. Reads a 5-bit louds from current bit "i"  (is is multiple of 5)
            louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
            //The minimum of a node in DFUDS is 1 or at the last position
            auto m = std::min(1, excess_lite::data.table[louds].e - delta);
            if(m <= d) {
                //If the excess is in the range, we can return the result
                //result.d = d; //result.j = i; //return result;
                return i;
            }
            i = i + excess_lite::node_length;

            //2. Chunkwise scan in chunks of 15 bits
            int64_t d_i = excess_lite::data.table[louds].e - delta;
            //uint8_t b_size = excess_lite::chunk_length;
            uint8_t prev_off = off ;
            const uint64_t* prev_word=word;;

            uint64_t nchunks = (limit - i)/ excess_lite::chunk_length;
            uint64_t it;
            for (it=0;it<nchunks;++it) {
                prev_word = word; prev_off = off;

                louds = sdsl::bits::read_int_and_move(word, off, excess_lite::chunk_length);
                if(d_i + excess_lite::data.table[louds].m <= d) {
                    word=prev_word; off=prev_off;
                    // i not increaset yet, so skipped.
                    break;
                }
                d_i = d_i + excess_lite::data.table[louds].e;
                i += excess_lite::chunk_length;
            }

            //3. Block-wise scan of the last (just 1,2, or 3 iterations) checking within the next 5-bit louds signatures.
            //   both if the previous scan found a match (and the loop break was done)
            //     or if the chunk-wise loop found no matches.

            /* i is the starting bit-offset to start  */
            uint64_t j = 0;
            while(1){
                louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
                if(d_i + excess_lite::data.table[louds].m <= d) {
                    return i+j;  //either i+5 or i+10.
                }
                d_i = d_i + excess_lite::data.table[louds].e;
                j += excess_lite::node_length;
            }
            return limit;  //shoud not reach this.
        }


        static void copy_subtreeFARI_ALONE(bitmap &tgt, uint64_t &p_tgt, const bitmap &src, uint64_t &p_src) {
            auto brj = fwdblock_delta_FARI(&src, p_src, 0, -1, src.size()); //the position is br.j
            auto e_src = brj + 5; //is the last position + 1
            tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);

            p_tgt += e_src-p_src;
            p_src = e_src;
        }
/**********************************************************************************************************************/

        static void copy_subtreeFARI_ALL_IN_ONE(bitmap &tgt, uint64_t &p_tgt, const bitmap &src, uint64_t &p_src) {
            //auto brj = fwdblock_delta_FARI(&src, p_src, 0, -1, src.size()); //the position is br.j

            // static uint64_t  fwdblock_delta_FARI(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
            /*  {*/
            uint16_t louds;
            uint64_t i=p_src;
            uint8_t delta=0;
            int64_t d=-1;
            uint64_t limit = src.size();
            uint64_t last_louds_to_copy;  //pos of louds signature where fwdsearchends;

            //1. Simulate the scan of the node starting from i with offset delta
            uint64_t w_i = i >> 6;
            uint8_t off = i & 0x3F;
            const uint64_t* word = &(src.data()[w_i]); /* OJO*/


             //* ESTO SE PUEDE PONER PARA MIRAR PRIMERO LA SIGUIENTE SIGNATURA, PERO REALMENTE NO ES NECESARIO.
             //* SÓLO MEJORARÍA EN EL ÚLTIMO NIVEL...
             //*
            //1. Reads a 5-bit louds from current bit "i"  (is is multiple of 5)
            louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
            //The minimum of a node in DFUDS is 1 or at the last position
            auto m = std::min(1, excess_lite::data.table[louds].e - delta);
            if(m <= d) {
                auto e_src = i + 5;   //is the last position + 1
                tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                p_tgt += e_src-p_src;
                p_src = e_src;
                return;
            }
            i = i + excess_lite::node_length;

            //2. Chunkwise scan in chunks of 15 bits
            int64_t d_i = excess_lite::data.table[louds].e - delta;
            uint8_t b_size = excess_lite::chunk_length;
            uint8_t prev_off = off ;
            const uint64_t* prev_word=word;;

            uint64_t nchunks = (limit - i)/ b_size;
            uint64_t it;
            for (it=0;it<nchunks;++it) {
                prev_word = word; prev_off = off;
                louds = sdsl::bits::read_int_and_move(word, off, b_size);
                if(d_i + excess_lite::data.table[louds].m <= d) {
                    word=prev_word; off=prev_off;
                    // i not increaset yet, so skipped.
                    break;
                }
                d_i = d_i + excess_lite::data.table[louds].e;
                i += b_size;
            }

            //3. Block-wise scan of the last (just 1,2, or 3 iterations) checking within the next 5-bit louds signatures.
            //   both if the previous scan found a match (and the loop break was done)
            //     or if the chunk-wise loop found no matches.

            /* i is the starting bit-offset to start  */
            uint64_t j = 0;
            while(1){
                louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
                if(d_i + excess_lite::data.table[louds].m <= d) {
                    last_louds_to_copy =  i+j;  //either i+5 or i+10.
                    break;
                }
                d_i = d_i + excess_lite::data.table[louds].e;
                j += excess_lite::node_length;
            }

            auto e_src = last_louds_to_copy + 5;   //is the last position + 1
            tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);

            p_tgt += e_src-p_src;
            p_src = e_src;
        }


       static void copy_subtreeFARI_ALL_IN_ONE_v2(bitmap &tgt, uint64_t &p_tgt, const bitmap &src, uint64_t &p_src) {
            //auto brj = fwdblock_delta_FARI(&src, p_src, 0, -1, src.size()); //the position is br.j

          //  constexpr uint64_t NCHUNKSBUFF = 1L<<23;  //1MByte  (so that holds in L1-L2)
            //constexpr uint64_t NCHUNKSBUFF = 1L<<26;  //8MByte (holds in L3)
            constexpr uint64_t NCHUNKSBUFF = 1L<<8;  //64 chunks of 15bits each
            // static uint64_t  fwdblock_delta_FARI(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
            /*  {*/
            uint16_t louds;
            uint64_t i=p_src;
            uint8_t delta=0;
            int64_t d=-1;
            uint64_t limit = src.size();
            uint64_t last_louds_to_copy;  //pos of louds signature where fwdsearchends;

            //1. Simulate the scan of the node starting from i with offset delta
            uint64_t w_i = i >> 6;
            uint8_t off = i & 0x3F;
            const uint64_t* word = &(src.data()[w_i]); /* OJO*/


             //* ESTO SE PUEDE PONER PARA MIRAR PRIMERO LA SIGUIENTE SIGNATURA, PERO REALMENTE NO ES NECESARIO.
             //* SÓLO MEJORARÍA EN EL ÚLTIMO NIVEL...
             //*
            //1. Reads a 5-bit louds from current bit "i"  (is is multiple of 5)
            louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
            //The minimum of a node in DFUDS is 1 or at the last position
            auto m = std::min(1, excess_lite::data.table[louds].e - delta);
            if(m <= d) {
                auto e_src = i + 5;   //is the last position + 1
                tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                p_tgt += e_src-p_src;
                p_src = e_src;
                return;
            }
            i = i + excess_lite::node_length;

            //2. Chunkwise scan in chunks of 15 bits
            int64_t d_i = excess_lite::data.table[louds].e - delta;
            constexpr uint8_t b_size = excess_lite::chunk_length;
            uint8_t prev_off = off ;
            const uint64_t* prev_word=word;;

            uint64_t nchunks = (limit - i)/ b_size;
            uint64_t nit2;
            while (nchunks >0) {
                bool broke = false;
                nit2 = (NCHUNKSBUFF>nchunks) ? nchunks: NCHUNKSBUFF;
                for (auto k=0;k<nit2; ++k) {
                    prev_word = word; prev_off = off;
                    louds = sdsl::bits::read_int_and_move(word, off, b_size);
                    if(d_i + excess_lite::data.table[louds].m <= d) {
                        word=prev_word; off=prev_off;
                        // i not increaset yet, so skipped.
                        broke = true;
                        break;
                    }
                    d_i = d_i + excess_lite::data.table[louds].e;
                    i += b_size;
                }
                nchunks -= nit2;

                //COPIAR BUFFER ACTUAL !!!
                if (!broke) {
                    auto e_src = i; // + 5;   //is the last position + 1
                    tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                    p_tgt += e_src-p_src;
                    p_src = e_src;
                }
                else {
                    break;
                }
            }

            //3. Block-wise scan of the last (just 1,2, or 3 iterations) checking within the next 5-bit louds signatures.
            //   both if the previous scan found a match (and the loop break was done)
            //     or if the chunk-wise loop found no matches.

            /* i is the starting bit-offset to start  */
            uint64_t j = 0;
            while(1){
                louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
                if(d_i + excess_lite::data.table[louds].m <= d) {
                    last_louds_to_copy =  i+j;  //either i+5 or i+10.
                    break;
                }
                d_i = d_i + excess_lite::data.table[louds].e;
                j += excess_lite::node_length;
            }

            auto e_src = last_louds_to_copy + 5;   //is the last position + 1
            tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);

            p_tgt += e_src-p_src;
            p_src = e_src;
        }

       static void copy_subtreeFARI_ALL_IN_ONE_v3(bitmap &tgt, uint64_t &p_tgt, const bitmap &src, uint64_t &p_src) {
            //auto brj = fwdblock_delta_FARI(&src, p_src, 0, -1, src.size()); //the position is br.j

          //  constexpr uint64_t NCHUNKSBUFF = 1L<<23;  //1MByte  (so that holds in L1-L2)
            //constexpr uint64_t NCHUNKSBUFF = 1L<<26;  //8MByte (holds in L3)
            constexpr uint64_t NCHUNKSBUFF = 1L<<8;  //64 chunks of 15bits each
            // static uint64_t  fwdblock_delta_FARI(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
            /*  {*/
            uint16_t louds;
            uint64_t i=p_src;
            uint8_t delta=0;
            int64_t d=-1;
            uint64_t limit = src.size();
            uint64_t last_louds_to_copy;  //pos of louds signature where fwdsearchends;

            //1. Simulate the scan of the node starting from i with offset delta
            uint64_t w_i = i >> 6;
            uint8_t off = i & 0x3F;
            const uint64_t* word = &(src.data()[w_i]); /* OJO*/


             //* ESTO SE PUEDE PONER PARA MIRAR PRIMERO LA SIGUIENTE SIGNATURA, PERO REALMENTE NO ES NECESARIO.
             //* SÓLO MEJORARÍA EN EL ÚLTIMO NIVEL...
             //*
            //1. Reads a 5-bit louds from current bit "i"  (is is multiple of 5)
            louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
            //The minimum of a node in DFUDS is 1 or at the last position
            auto m = std::min(1, excess_lite::data.table[louds].e - delta);
            if(m <= d) {
                auto e_src = i + 5;   //is the last position + 1
                tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                p_tgt += e_src-p_src;
                p_src = e_src;
                return;
            }
            i = i + excess_lite::node_length;

            //2. Chunkwise scan in chunks of 15 bits
            int64_t d_i = excess_lite::data.table[louds].e - delta;
            constexpr uint8_t b_size = excess_lite::chunk_length;
            uint8_t prev_off = off ;
            const uint64_t* prev_word=word;;

            uint64_t nchunks = (limit - i)/ b_size;
            uint64_t nit2;
            while (nchunks >0) {
                bool found = false;
                nit2 = (NCHUNKSBUFF>nchunks) ? nchunks: NCHUNKSBUFF;

                prev_word = word; prev_off = off;
                for (auto k=0;k<nit2; ++k) {
                    louds = sdsl::bits::read_int_and_move(word, off, b_size);
                    found |= (d_i + excess_lite::data.table[louds].m <= d);
                    d_i = d_i + excess_lite::data.table[louds].e;
                }

                if (!found) {   //
                    i += nit2*b_size;
                    auto e_src = i; // + 5;   //is the last position + 1
                    tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                    p_tgt += e_src-p_src;
                    p_src = e_src;
                    nchunks -= nit2;
                    continue;
                }

                word=prev_word; off=prev_off;

                for (auto k=0;k<nit2; ++k) {
                    prev_word = word; prev_off = off;
                    louds = sdsl::bits::read_int_and_move(word, off, b_size);
                    if(d_i + excess_lite::data.table[louds].m <= d) {
                        word=prev_word; off=prev_off;
                        // i not increaset yet, so skipped.
                        found = true;
                        break;
                    }
                    d_i = d_i + excess_lite::data.table[louds].e;
                    i += b_size;
                }
                nchunks -= nit2;

                //COPIAR BUFFER ACTUAL !!!
                if (!found) {
                    auto e_src = i; // + 5;   //is the last position + 1
                    tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                    p_tgt += e_src-p_src;
                    p_src = e_src;
                }
                else {
                    break;
                }
            }

            //3. Block-wise scan of the last (just 1,2, or 3 iterations) checking within the next 5-bit louds signatures.
            //   both if the previous scan found a match (and the loop break was done)
            //     or if the chunk-wise loop found no matches.

            /* i is the starting bit-offset to start  */
            uint64_t j = 0;
            while(1){
                louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
                if(d_i + excess_lite::data.table[louds].m <= d) {
                    last_louds_to_copy =  i+j;  //either i+5 or i+10.
                    break;
                }
                d_i = d_i + excess_lite::data.table[louds].e;
                j += excess_lite::node_length;
            }

            auto e_src = last_louds_to_copy + 5;   //is the last position + 1
            tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);

            p_tgt += e_src-p_src;
            p_src = e_src;
        }

/**********************************************************************************************************************/

        static void copy_subtreeFARI_ALL_IN_ONE_v30(bitmap &tgt, uint64_t &p_tgt, const bitmap &src, uint64_t &p_src) {
             //auto brj = fwdblock_delta_FARI(&src, p_src, 0, -1, src.size()); //the position is br.j

          //  constexpr uint64_t NCHUNKSBUFF = 1L<<23;  //1MByte  (so that holds in L1-L2)
            //constexpr uint64_t NCHUNKSBUFF = 1L<<26;  //8MByte (holds in L3)
            constexpr uint64_t NCHUNKSBUFF = 1L<<8;  //64 chunks of 15bits each
            // static uint64_t  fwdblock_delta_FARI(const bitmap *bv, uint64_t i, uint8_t delta, int64_t d, uint64_t limit) {
            /*  {*/
            uint16_t louds;
            uint64_t i=p_src;
            uint8_t delta=0;
            int64_t d=-1;
            uint64_t limit = src.size();
            uint64_t last_louds_to_copy;  //pos of louds signature where fwdsearchends;

            //1. Simulate the scan of the node starting from i with offset delta
            uint64_t w_i = i >> 6;
            uint8_t off = i & 0x3F;
            const uint64_t* word = &(src.data()[w_i]); /* OJO*/


             //* ESTO SE PUEDE PONER PARA MIRAR PRIMERO LA SIGUIENTE SIGNATURA, PERO REALMENTE NO ES NECESARIO.
             //* SÓLO MEJORARÍA EN EL ÚLTIMO NIVEL...
             /*
            //1. Reads a 5-bit louds from current bit "i"  (is is multiple of 5)
            louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
            //The minimum of a node in DFUDS is 1 or at the last position
            auto m = std::min(1, excess_lite::data.table[louds].e - delta);
            if(m <= d) {
                auto e_src = i + 5;   //is the last position + 1
                tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                p_tgt += e_src-p_src;
                p_src = e_src;
                return;
            }
            i = i + excess_lite::node_length;*/

            //2. Chunkwise scan in chunks of 15 bits
            //int64_t d_i = excess_lite::data.table[louds].e - delta;
            int64_t d_i = 0;
            constexpr uint8_t b_size = excess_lite::chunk_length;
            uint8_t prev_off = off ;
            const uint64_t* prev_word=word;;

            uint64_t nchunks = (limit - i)/ b_size;
            uint64_t nit2, k;
            bool found = (nchunks == 0);

            while (!found) {
                nit2 = (NCHUNKSBUFF>nchunks) ? nchunks: NCHUNKSBUFF;

                for (k=0;k<nit2; ++k) {
                    louds = sdsl::bits::read_int_and_move(word, off, b_size);
                    found |= (d_i + excess_lite::data.table[louds].m <= d);
                    k+= (found <<20);
                    d_i = d_i + excess_lite::data.table[louds].e;
                }

                if (!found) {   //
                    i += nit2*b_size;
                    auto e_src = i; // + 5;   //is the last position + 1
                    tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                    p_tgt += e_src-p_src;
                    p_src = e_src;
                    nchunks -= nit2;
                    continue;
                }
                nit2 = k - (1 << 20)-1;
                i += nit2*b_size;
                d_i = d_i - excess_lite::data.table[louds].e;


                //COPIAR BUFFER ACTUAL !!!
                auto e_src = i; // + 5;   //is the last position + 1
                tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);
                p_tgt += e_src-p_src;
                p_src = e_src;

                word= &(src.data()[i >> 6]);
                off= i & 0x3F;

            }

            //3. Block-wise scan of the last (just 1,2, or 3 iterations) checking within the next 5-bit louds signatures.
            //   both if the previous scan found a match (and the loop break was done)
            //     or if the chunk-wise loop found no matches.

            /* i is the starting bit-offset to start  */
            uint64_t j = 0;
            while(1){
                louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
                if(d_i + excess_lite::data.table[louds].m <= d) {
                    last_louds_to_copy =  i+j;  //either i+5 or i+10.
                    break;
                }
                d_i = d_i + excess_lite::data.table[louds].e;
                j += excess_lite::node_length;
            }

            auto e_src = last_louds_to_copy + 5;   //is the last position + 1
            tgt.copy_bits(p_tgt, src, p_src, e_src-p_src);

            p_tgt += e_src-p_src;
            p_src = e_src;
        }

/**********************************************************************************************************************/



        /**********************************************************************************************************************/

        static void child0(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            if (!(sign_b & 2)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, a, p_a);
            }else if (!(sign_a & 2)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, b, p_b);
            }else{
                rec_merge_v1(tgt, p_tgt, a, p_a, b, p_b);
            }
        }

        static void child1(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            if (!(sign_b & 4)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, a, p_a);
            }else if (!(sign_a & 4)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, b, p_b);
            }else{
                rec_merge_v1(tgt, p_tgt, a, p_a, b, p_b);
            }
        }

        static void child2(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            if (!(sign_b & 8)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, a, p_a);
            }else if (!(sign_a & 8)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, b, p_b);
            }else{
                rec_merge_v1(tgt, p_tgt, a, p_a, b, p_b);
            }
        }

        static void child3(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            if (!(sign_b & 16)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, a, p_a);
            }else if (!(sign_a & 16)) {
                copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, b, p_b);
            }else{
                rec_merge_v1(tgt, p_tgt, a, p_a, b, p_b);
            }
        }

        static void child_sign_0(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            return;
        }

        static void child_sign_1(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_2(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_3(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_4(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }


        static void child_sign_5(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_6(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_7(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_8(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_9(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_10(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_11(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_12(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }


        static void child_sign_13(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_14(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }

        static void child_sign_15(uint8_t sign_a, uint8_t sign_b, bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            child0(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            child3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
        }


        using child_sign_func_t = void(*)(uint8_t, uint8_t, bitmap&, uint64_t&, const bitmap&, uint64_t&, const bitmap&, uint64_t&);

        static child_sign_func_t* get_child_sign_functions() {
            static child_sign_func_t funcs[16] = {
                child_sign_0,  child_sign_1,  child_sign_2,  child_sign_3,
                child_sign_4,  child_sign_5,  child_sign_6,  child_sign_7,
                child_sign_8,  child_sign_9,  child_sign_10, child_sign_11,
                child_sign_12, child_sign_13, child_sign_14, child_sign_15
            };
            return funcs;
        }




        /**********************************************************************************************************************/

        static void rec_merge(bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask, c;
            sign_a = read_louds(a, p_a);
            sign_b = read_louds(b, p_b);
            sign = sign_a | sign_b;
            add_sign(tgt, p_tgt, sign);
            //Update to the next signature
            p_a += 5;
            p_b += 5;
            p_tgt += 5;
            if (!(sign & 0x1)) {
                //If the node is not the last internal node
                while (sign) {
                    c = sdsl::bits::lo(sign);
                    mask = (1 << c);
                    if (!(sign_b & mask)) {
                        //                           copy_subtree(tgt, p_tgt, a, p_a);
                        //                            copy_subtreeFARI_ALONE(tgt, p_tgt, a, p_a);
                        //                            copy_subtreeFARI_ALL_IN_ONE(tgt, p_tgt, a, p_a);
                        copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, a, p_a);
                        //                            copy_subtreeFARI_ALL_IN_ONE_v3(tgt, p_tgt, a, p_a);
                        //                            copy_subtreeFARI_ALL_IN_ONE_v30(tgt, p_tgt, a, p_a);
                    }else if (!(sign_a & mask)) {
                        //                            copy_subtree(tgt, p_tgt, b, p_b);
                        //                            copy_subtreeFARI_ALONE(tgt, p_tgt, b, p_b);
                        //                            copy_subtreeFARI_ALL_IN_ONE(tgt, p_tgt, b, p_b);
                        copy_subtreeFARI_ALL_IN_ONE_v2(tgt, p_tgt, b, p_b);
                        //                            copy_subtreeFARI_ALL_IN_ONE_v3(tgt, p_tgt, a, p_a);
                        //                            copy_subtreeFARI_ALL_IN_ONE_v30(tgt, p_tgt, a, p_a);
                    }else{
                        rec_merge(tgt, p_tgt, a, p_a, b, p_b);
                    }
                    sign &= ~mask;
                }
            }
        }

        static void rec_merge_v1(bitmap &tgt, uint64_t &p_tgt, const bitmap &a, uint64_t &p_a, const bitmap &b, uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask, c;
            sign_a = read_louds(a, p_a);
            sign_b = read_louds(b, p_b);
            sign = sign_a | sign_b;
            add_sign(tgt, p_tgt, sign);
            //Update to the next signature
            p_a += 5;
            p_b += 5;
            p_tgt += 5;
            switch (sign) {
                case 2: child_sign_1(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 4: child_sign_2(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 6: child_sign_3(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 8: child_sign_4(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 10: child_sign_5(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 12: child_sign_6(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 14: child_sign_7(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 16: child_sign_8(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 18: child_sign_9(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 20: child_sign_10(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 22: child_sign_11(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 24: child_sign_12(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 26: child_sign_13(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 28: child_sign_14(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                case 30: child_sign_15(sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b); break;
                default: break;
            }
            /*if (!(sign & 0x1)) {
                //If the node is not the last internal node
                sign = sign >> 1;
                get_child_sign_functions()[sign](sign_a, sign_b, tgt, p_tgt, a, p_a, b, p_b);
            }*/
        }


        template<class MatrixA, class MatrixB>
        static void rec_msum(bitmap &tgt, uint64_t &p_tgt, const MatrixA &a, uint64_t &p_a, const MatrixB &b,
                             uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
            sign = sign_a | sign_b;
            add_sign(tgt, p_tgt, sign);
            //Update to the next signature
            p_a += 5;
            p_b += 5;
            p_tgt += 5;
            if (!(sign & 0x1)) {
                //If the node is not the last internal node
                for (uint8_t c = 1; c <= 4; ++c) {
                    //Check each possible child
                    mask = (1 << c);
                    if (sign & mask) {
                        if ((sign_a & mask) && (sign_b & mask)) {
                            //Both signatures have the bit active
                            rec_msum(tgt, p_tgt, a, p_a, b, p_b);
                        } else if (sign_a & mask) {
                            //Only a has the bit active
                            auto r = a.range_leaves(sign_a, p_a);
                            tgt.copy_bits(p_tgt, a.bv, p_a, r.second - r.first + 1);
                            p_tgt += r.second - r.first + 1;
                            p_a = r.second + 1;
                        } else {
                            //Only b has the bit active
                            auto r = b.range_leaves(sign_b, p_b);
                            tgt.copy_bits(p_tgt, b.bv, p_b, r.second - r.first + 1);
                            p_tgt += r.second - r.first + 1;
                            p_b = r.second + 1;
                        }
                    }
                }
            }
        }

        template<class MatrixA, class MatrixB>
        static void rec_msum_checksize(bitmap &tgt, uint64_t &p_tgt, const MatrixA &a, uint64_t &p_a, const MatrixB &b,
                             uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
            sign = sign_a | sign_b;
            check_resize(p_tgt+5, tgt);
            add_sign(tgt, p_tgt, sign);
            //Update to the next signature
            p_a += 5;
            p_b += 5;
            p_tgt += 5;
            if (!(sign & 0x1)) {
                //If the node is not the last internal node
                for (uint8_t c = 1; c <= 4; ++c) {
                    //Check each possible child
                    mask = (1 << c);
                    if (sign & mask) {
                        if ((sign_a & mask) && (sign_b & mask)) {
                            //Both signatures have the bit active
                            rec_msum_checksize(tgt, p_tgt, a, p_a, b, p_b);
                        } else if (sign_a & mask) {
                            //Only a has the bit active
                            auto r = a.range_leaves(sign_a, p_a);
                            check_resize(p_tgt+(r.second - r.first + 1), tgt);
                            tgt.copy_bits(p_tgt, a.bv, p_a, r.second - r.first + 1);
                            p_tgt += r.second - r.first + 1;
                            p_a = r.second + 1;
                        } else {
                            //Only b has the bit active
                            auto r = b.range_leaves(sign_b, p_b);
                            check_resize(p_tgt+(r.second - r.first + 1), tgt);
                            tgt.copy_bits(p_tgt, b.bv, p_b, r.second - r.first + 1);
                            p_tgt += r.second - r.first + 1;
                            p_b = r.second + 1;
                        }
                    }
                }
            }
        }

        template<class MatrixA, class MatrixB>
        static bool rec_and(bitmap &tgt, uint64_t &p_tgt, const MatrixA &a, uint64_t p_a, const MatrixB &b,
                             uint64_t p_b) {
            uint8_t sign_a, sign_b, sign;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);

            if (sign_a & 0x1) {
                sign = sign_a & sign_b;
                if (sign) {
                    check_resize(p_tgt+5, tgt);
                    add_sign(tgt, p_tgt, sign);
                    p_tgt += 5; //next signature
                    return true;
                }
            }else {
                uint64_t parent = p_tgt;
                uint64_t n_a = a.children(sign_a);
                uint64_t n_b = b.children(sign_b);
                p_tgt += 5; sign = 0;
                for (uint8_t c = 0; c < 4; ++c) {
                    if (get_value(sign_a, c) && get_value(sign_b, c)) {
                        auto t_a = util::louds::get_ith(sign_a, c);
                        auto t_b = util::louds::get_ith(sign_b, c);
                        sign |= rec_and(tgt, p_tgt, a,  a.child(sign_a, p_a, t_a , n_a), b,
                            b.child(sign_b, p_b, t_b, n_b)) << (c+1);
                    }
                }
                if (sign) {
                    add_sign(tgt, parent, sign); //must be enough space for the signature
                    return true;
                }
                p_tgt = parent; //postion to parent if there is no children

            }
            return false;

        }


        typedef struct {
            bool res = false;
            uint64_t p_a = 0;
            uint64_t p_b = 0;
        } and_result_t;

        template<class MatrixA, class MatrixB>
        static and_result_t rec_and_opt(bitmap &tgt, uint64_t &p_tgt,
                    const MatrixA &a, uint64_t p_a, const MatrixB &b, uint64_t p_b) {

            uint8_t sign_a, sign_b, sign;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);

            and_result_t ans, aux;
            if (sign_a & 0x1) {
                sign = sign_a & sign_b;
                ans.p_a = p_a + 5; ans.p_b = p_b + 5;
                if (sign) {
                    add_sign(tgt, p_tgt, sign);
                    p_tgt += 5; //next signature
                    ans.res = true;
                    return ans;
                }
                return ans;
            }else {
                uint64_t parent = p_tgt;

                //children positions (c_x[4] is the next subtree)
                uint64_t c_a[5], c_b[5];
                for (uint8_t c = 1; c < 5; ++c) {
                    c_a[c] = 0; c_b[c] = 0;
                }
                c_a[0] = p_a+5; c_b[0] = p_b+5;

                uint64_t n_a = a.children(sign_a);
                uint64_t n_b = b.children(sign_b);
                p_tgt += 5; sign = 0;
                auto k = (sign_a & sign_b) >> 1; //children with chances to be solution
                while (k) {
                    auto c = sdsl::bits::lo(k); //first candidate

                    if (!c_a[c]) {
                        auto t_a = util::louds::get_ith(sign_a, c);
                        c_a[c] = a.child(sign_a, p_a, t_a , n_a);
                    }

                    if (!c_b[c]) {
                        auto t_b = util::louds::get_ith(sign_b, c);
                        c_b[c] = b.child(sign_b, p_b, t_b, n_b);
                    }
                    aux = rec_and_opt(tgt, p_tgt, a,  c_a[c], b,c_b[c]);
                    if (!c_a[c+1]) c_a[c+1] = aux.p_a;
                    if (!c_b[c+1]) c_b[c+1] = aux.p_b;
                    sign |= aux.res << (c+1);
                    k = k & sdsl::bits::lo_unset[c+1]; //clear the previous candidate
                }
                ans.p_a = c_a[4]; ans.p_b = c_b[4];
                if (sign) {
                    add_sign(tgt, parent, sign); //must be enough space for the signature
                    ans.res = true;
                    return ans;
                }
                p_tgt = parent; //postion to parent if there is no children
                return ans;
            }

        }

        template<class Matrix>
        static void rec_mult_vec(std::vector<double> &r, const Matrix &a, uint64_t &p_a, const std::vector<double> &v,
                                const uint64_t side, const uint64_t row, const uint64_t col) {
            uint8_t sign_a, c;
            sign_a = read_louds(a.bv, p_a);
            p_a += 5;
            if (sign_a & 0x1) {
                sign_a = sign_a >> 1; //remove the first bit
                while (sign_a) {
                    c = sdsl::bits::lo(sign_a); //the child
                    r[row + (c >> 1)] += v[col + (c & 1)];
                    sign_a = sign_a & sdsl::bits::lo_unset[c+1]; //remove the child from the signature
                }
            }else {
                uint64_t next_side = side >> 1;
                sign_a = sign_a >> 1; //remove the first bit
                while (sign_a) {
                    c = sdsl::bits::lo(sign_a); //the child
                    rec_mult_vec(r, a, p_a, v, next_side, row + (c >> 1) * next_side, col + (c & 1) * next_side);
                    sign_a = sign_a & sdsl::bits::lo_unset[c+1]; //remove the child from the signature
                }
            }
        }


        inline static bool get_value(uint8_t sign, uint8_t i) {
            return (sign >> (i + 1)) & 0x1;
        }

        inline static void check_resize(uint64_t pos, bitmap &bv) {
            //if(pos >= bv.size()) {
            //    bv.resize(std::max(64UL, pos));
            //}
            bv.resize(pos);
        }

        template<class Matrix>
        static void prepare(uint64_t c_a1, uint64_t c_b1, uint64_t c_a2, uint64_t c_b2,
                            bitmap &part_1, bitmap &part_2,
                            const Matrix &a,
                            const Matrix &b) {
            if (c_a1 && c_b1) {
#if VERBOSE
                /*std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                std::cout << "i1:" << (uint64_t) i1 << " j1:" << (uint64_t) j1 << std::endl;
                std::cout << "ith i1: " << (uint64_t) util::louds::get_ith(sign_a, i1) << std::endl;
                std::cout << "ith j1: " << (uint64_t) util::louds::get_ith(sign_b, j1) << std::endl;*/
#endif
                rec_mult(part_1, 5, a, c_a1, b, c_b1);
            }
            if (c_a2 && c_b2) {
#if VERBOSE
                /* std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                 std::cout << "i2:" << (uint64_t) i2 << " j2:" << (uint64_t) j2 << std::endl;
                 std::cout << "ith i2: " << (uint64_t) util::louds::get_ith(sign_a, i2) << std::endl;
                 std::cout << "ith j2: " <<(uint64_t) util::louds::get_ith(sign_b, j2) << std::endl;*/
#endif
                rec_mult(part_2, 5, a, c_a2, b, c_b2);
            }
        };


        template<class Matrix>
        static void prepare3(uint64_t c_a1, uint64_t c_b1, uint64_t c_a2, uint64_t c_b2,
                             bitmap &part_1, bitmap &part_2,
                             const Matrix &a,
                             const Matrix &b) {
            if (c_a1 && c_b1) {
#if VERBOSE
                /*std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                std::cout << "i1:" << (uint64_t) i1 << " j1:" << (uint64_t) j1 << std::endl;
                std::cout << "ith i1: " << (uint64_t) util::louds::get_ith(sign_a, i1) << std::endl;
                std::cout << "ith j1: " << (uint64_t) util::louds::get_ith(sign_b, j1) << std::endl;*/
#endif
                rec_mult3(part_1, 5, a, c_a1, b, c_b1);
            }
            if (c_a2 && c_b2) {
#if VERBOSE
                /* std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                 std::cout << "i2:" << (uint64_t) i2 << " j2:" << (uint64_t) j2 << std::endl;
                 std::cout << "ith i2: " << (uint64_t) util::louds::get_ith(sign_a, i2) << std::endl;
                 std::cout << "ith j2: " <<(uint64_t) util::louds::get_ith(sign_b, j2) << std::endl;*/
#endif
                rec_mult3(part_2, 5, a, c_a2, b, c_b2);
            }
        };


        struct partition {
            bitmap bv;
            array<uint> nodes;
        };

        template<class Matrix>
        static void prepare2(uint64_t c_a1, uint64_t c_b1, uint64_t c_a2, uint64_t c_b2,
                             partition &part_1, partition &part_2,
                             const Matrix &a,
                             const Matrix &b) {
            if (c_a1 && c_b1) {
#if VERBOSE
                /*std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                std::cout << "i1:" << (uint64_t) i1 << " j1:" << (uint64_t) j1 << std::endl;
                std::cout << "ith i1: " << (uint64_t) util::louds::get_ith(sign_a, i1) << std::endl;
                std::cout << "ith j1: " << (uint64_t) util::louds::get_ith(sign_b, j1) << std::endl;*/
#endif
                rec_mult2(part_1, 5, a, c_a1, b, c_b1);
            }
            if (c_a2 && c_b2) {
#if VERBOSE
                /* std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                 std::cout << "i2:" << (uint64_t) i2 << " j2:" << (uint64_t) j2 << std::endl;
                 std::cout << "ith i2: " << (uint64_t) util::louds::get_ith(sign_a, i2) << std::endl;
                 std::cout << "ith j2: " <<(uint64_t) util::louds::get_ith(sign_b, j2) << std::endl;*/
#endif
                rec_mult2(part_2, 5, a, c_a2, b, c_b2);
            }
        };

        static void copy_subtree2(partition &tgt, uint64_t &p_tgt, const partition &src, uint64_t &p_src) {
            auto i = p_src / 5; //position of the node
            auto length = 5 + src.nodes[i] * 5;
            tgt.bv.copy_bits(p_tgt, src.bv, p_src, length);
            tgt.nodes.push_back(src.nodes, i, src.nodes[i] + 1);
            /*tgt.children.push_back(src.children[i]);
            for(uint j = 0; j < src.children[i]; ++j) {
                tgt.children.push_back(src.children[i+1+j]);
            }*/
            //std::move(src.children.begin()+i, src.children.begin()+i+src.children[i], tgt.children.end());
            /*for(uint64_t i = p_src; i < e_src; ++i) {
                std::cout << (src[i] ? "1" : "0");
            }
            std::cout << std::endl;
            std::cout << "total_bits=" << e_src-p_src << std::endl;*/
            p_tgt += length;
            p_src += length;
        }

        static void copy_subtree4(partition &tgt, uint64_t &p_tgt, const partition &src, uint64_t &p_src, uint level,
                                  uint max_level) {
            if (level < max_level) {
                auto i = p_src / 5; //position of the node
                auto length = 5 + src.nodes[i] * 5;
                tgt.bv.copy_bits(p_tgt, src.bv, p_src, length);
                tgt.nodes.push_back(src.nodes, i, src.nodes[i] + 1);
                p_tgt += length;
                p_src += length;
            } else {
                auto br = cds::fwdblock_delta(&src.bv, p_src, 0, -1, src.bv.size()); //the position is br.j
                auto length = br.j + 5 - p_src;
                tgt.bv.copy_bits(p_tgt, src.bv, p_src, length);
                if (level == max_level) {
                    tgt.nodes.push_back(br.j - p_src);
                }
                p_tgt += length;
                p_src += length;
            }
        }

        static void copy_partition(const partition &src, partition &tgt, uint64_t &p_tgt) {
            tgt.bv.resize(p_tgt + src.bv.size());
            tgt.bv.copy_bits(p_tgt, src.bv, 0, src.bv.size());
            tgt.nodes.push_back(src.nodes, 0, src.nodes.size());
            p_tgt += src.bv.size();
            //TODO improve this
            /*for(uint64_t i = 0; i < src.children.size(); ++i) {
                tgt.children.push_back(src.children[i]);
            }*/
        }

        static uint rec_merge2(partition &tgt, uint64_t &p_tgt, const partition &a, uint64_t &p_a, const partition &b,
                               uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
            sign = sign_a | sign_b;
            add_sign(tgt.bv, p_tgt, sign);
            tgt.nodes.push_back(0);
            uint64_t node_info = tgt.nodes.size() - 1;
            //std::cout << "Pos: " << tgt.children.size()-1  << "P_tgt: " << p_tgt << std::endl;
            //Update to the next signature
            p_a += 5;
            p_b += 5;
            p_tgt += 5;
            uint64_t l = p_tgt;
            if (!(sign & 0x1)) {
                //If the node is not the last internal node
                for (uint8_t c = 1; c <= 4; ++c) {
                    //Check each possible child
                    mask = (1 << c);
                    if (sign & mask) {
                        if (!(sign_b & mask)) {
                            copy_subtree2(tgt, p_tgt, a, p_a);
                        } else if (!(sign_a & mask)) {
                            copy_subtree2(tgt, p_tgt, b, p_b);
                        } else {
                            rec_merge2(tgt, p_tgt, a, p_a, b, p_b);
                        }
                    }
                }
            }
            l = p_tgt - l; //number of bits
            tgt.nodes[node_info] = l / 5; //number of children
            return l / 5;
        }

        static uint rec_merge4(partition &tgt, uint64_t &p_tgt, const partition &a, uint64_t &p_a, const partition &b,
                               uint64_t &p_b,
                               uint level, uint max_level) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
            sign = sign_a | sign_b;
            add_sign(tgt.bv, p_tgt, sign);
            uint64_t node_info = tgt.nodes.size();
            if (level <= max_level) tgt.nodes.push_back(0);


            //std::cout << "Pos: " << tgt.children.size()-1  << "P_tgt: " << p_tgt << std::endl;
            //Update to the next signature
            p_a += 5;
            p_b += 5;
            p_tgt += 5;
            uint64_t l = p_tgt;
            if (!(sign & 0x1)) {
                //If the node is not the last internal node
                for (uint8_t c = 1; c <= 4; ++c) {
                    //Check each possible child
                    mask = (1 << c);
                    if (sign & mask) {
                        if (!(sign_a & mask)) {
                            copy_subtree4(tgt, p_tgt, b, p_b, level + 1, max_level);
                        } else if (!(sign_b & mask)) {
                            copy_subtree4(tgt, p_tgt, a, p_a, level + 1, max_level);
                        } else {
                            rec_merge4(tgt, p_tgt, a, p_a, b, p_b, level + 1, max_level);
                        }
                    }
                }
            }
            l = p_tgt - l; //number of bits
            if (level <= max_level) tgt.nodes[node_info] = l / 5; //number of children
            return l / 5;
        }


        static uint combine2(const partition &part_1, const partition &part_2,
                             partition &tgt, uint64_t &p_tgt) {
            if (part_1.bv.empty() && part_2.bv.empty()) return 0;

            uint64_t p_1 = 0, p_2 = 0;
            if (part_2.bv.empty()) {
                copy_partition(part_1, tgt, p_tgt);
                return part_1.nodes[0] + 1;
            }
            if (part_1.bv.empty()) {
                copy_partition(part_2, tgt, p_tgt);
                return part_2.nodes[0] + 1;
            }
            check_resize(p_tgt + part_1.bv.size() + part_2.bv.size(), tgt.bv);
            auto n = rec_merge2(tgt, p_tgt, part_1, p_1, part_2, p_2);
            //p_tgt += part_1.size() + part_2.size();
            tgt.bv.resize(p_tgt);
            return n + 1;
        }

        static bool combine4(partition &part_1, partition &part_2, partition &tgt, uint level, uint max_level) {
            if (part_1.bv.empty() && part_2.bv.empty()) return false;

            if (part_2.bv.empty()) {
                tgt = std::move(part_1);
                return true;
            }
            if (part_1.bv.empty()) {
                tgt = std::move(part_2);
                return true;
            }
            uint64_t p_1 = 0, p_2 = 0, p_tgt = 0;
            check_resize(part_1.bv.size() + part_2.bv.size(), tgt.bv);
            rec_merge4(tgt, p_tgt, part_1, p_1, part_2, p_2, level, max_level);
            //p_tgt += part_1.size() + part_2.size();
            tgt.bv.resize(p_tgt);
            return true;
        }

        template<class Matrix>
        static bool rec_mult2(partition &tgt, uint64_t gap, const Matrix &a, uint64_t &p_a, const Matrix &b,
                              uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
#if VERBOSE
            std::cout << "In A: Position= " <<  p_a << " Sign=" << (uint64_t) sign_a << std::endl;
            std::cout << "In B: Position= " <<  p_b << " Sign=" << (uint64_t) sign_b << std::endl;
#endif

            if (sign_a & 0x1) {
                sign = (((get_value(sign_a, 0) & get_value(sign_b, 0)) | (get_value(sign_a, 1) & get_value(sign_b, 2)))
                        << 1) +
                       (((get_value(sign_a, 0) & get_value(sign_b, 1)) | (get_value(sign_a, 1) & get_value(sign_b, 3)))
                        << 2) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 0)) | (get_value(sign_a, 3) & get_value(sign_b, 2)))
                        << 3) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 1)) | (get_value(sign_a, 3) & get_value(sign_b, 3)))
                        << 4);
                if (sign > 0) {
                    ++sign; //add the 1bit of the last interanal node
                    tgt.bv.from_sign(sign);
                    tgt.nodes.push_back(0);
#if VERBOSE
                    std::cout << "Sign in last internal node: " << (uint64_t) sign << std::endl;
#endif
                    return true;
                }
#if VERBOSE
                std::cout << "No solution in last internal node" << std::endl;
#endif
                return false;
            }


            uint sol[4];
            uint64_t p_tgt = gap; //reserve the first 5 bits for the signature of the root

            uint64_t c_a[4], c_b[4];
            uint64_t n_a = a.children(sign_a);
            uint64_t n_b = b.children(sign_b);

            //avoid some child calls
            //A0 * B0 + A1 * B2
            //A0 * B1 + A1 * B3
            //A2 * B0 + A3 * B2
            //A2 * B1 + A3 * B3
            uint8_t t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                c_a[i - 1] = 0;
                if (sign_a & (0x1 << i)) {
                    if (sign_b & mult_col[i - 1]) {
                        c_a[i - 1] = a.child(sign_a, p_a, t, n_a);
                    }
                    ++t;
                } else {
                    c_a[i - 1] = 0;
                }
            }
            t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_b & (0x1 << i)) {
                    if (sign_a & mult_row[i - 1]) {
                        c_b[i - 1] = b.child(sign_b, p_b, t, n_b);
                    }
                    ++t;
                } else {
                    c_b[i - 1] = 0;
                }
            }


            /*for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_a & (0x1 << i)){
                    c_a[i-1] = a.child(sign_a, p_a, t++, n_a);
                } else {
                    c_a[i-1] = 0;
                }
            }
            t = 1;
            //A0 * B0 + A1 * B2
            //A0 * B1 + A1 * B3
            //A2 * B0 + A3 * B2
            //A2 * B1 + A3 * B3
            for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_b & (0x1 << i)){
                    c_b[i-1] = b.child(sign_b, p_b, t++, n_b);
                } else {
                    c_b[i-1] = 0;
                }
            }*/

            tgt.nodes.push_back(0); //first element
            uint children = 0;
            //A0 * B0 + A1 * B2
#if VERBOSE
            std::cout << "A0 * B0 + A1 * B2" << std::endl;
#endif
            //{
            partition part_1, part_2;
            prepare2(c_a[0], c_b[0], c_a[1], c_b[2], part_1, part_2, a, b);
            //prepare_old(0, 0, 1, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[0] = combine2(part_1, part_2, tgt, p_tgt);
            children += sol[0];
            //}

            //A0 * B1 + A1 * B3
#if VERBOSE
            std::cout << "A0 * B1 + A1 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.bv.clear();
            part_2.bv.clear();
            part_1.nodes.clear();
            part_2.nodes.clear();
            prepare2(c_a[0], c_b[1], c_a[1], c_b[3], part_1, part_2, a, b);
            //prepare_old(0, 1, 1, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[1] = combine2(part_1, part_2, tgt, p_tgt);
            children += sol[1];
            //}

            //A2 * B0 + A3 * B2
#if VERBOSE
            std::cout << "A2 * B0 + A3 * B2" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.bv.clear();
            part_2.bv.clear();
            part_1.nodes.clear();
            part_2.nodes.clear();
            prepare2(c_a[2], c_b[0], c_a[3], c_b[2], part_1, part_2, a, b);
            //prepare_old(2, 0, 3, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[2] = combine2(part_1, part_2, tgt, p_tgt);
            children += sol[2];
            //}
            //A2 * B1 + A3 * B3
#if VERBOSE
            std::cout << "A2 * B1 + A3 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.bv.clear();
            part_2.bv.clear();
            part_1.nodes.clear();
            part_2.nodes.clear();
            prepare2(c_a[2], c_b[1], c_a[3], c_b[3], part_1, part_2, a, b);
            //prepare_old(2, 1, 3, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[3] = combine2(part_1, part_2, tgt, p_tgt);
            children += sol[3];
            //}

            if (p_tgt == gap) return false; //If the tree is empty, we return false

            //if(!sol[0] && !sol[1] && !sol[2] && !sol[3]) return false;

            sign = ((sol[0] > 0) << 1) + ((sol[1] > 0) << 2) + ((sol[2] > 0) << 3) + ((sol[3] > 0) << 4);
            sdsl::bits::write_int(tgt.bv.data(), sign, gap - 5, 5);
            tgt.nodes[0] = children; //number of children
            return true;
        }

        template<class Matrix>
        static void prepare4(uint64_t c_a1, uint64_t c_b1, uint64_t c_a2, uint64_t c_b2,
                             partition &part_1, partition &part_2,
                             const Matrix &a,
                             const Matrix &b,
                             uint level, uint max_level) {
            if (c_a1 && c_b1) {
#if VERBOSE
                /*std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                std::cout << "i1:" << (uint64_t) i1 << " j1:" << (uint64_t) j1 << std::endl;
                std::cout << "ith i1: " << (uint64_t) util::louds::get_ith(sign_a, i1) << std::endl;
                std::cout << "ith j1: " << (uint64_t) util::louds::get_ith(sign_b, j1) << std::endl;*/
#endif
                rec_mult4(part_1, 5, a, c_a1, b, c_b1, level, max_level);
            }
            if (c_a2 && c_b2) {
#if VERBOSE
                /* std::cout << "p_b: " << p_b << " p_a: " << p_a << std::endl;
                 std::cout << "i2:" << (uint64_t) i2 << " j2:" << (uint64_t) j2 << std::endl;
                 std::cout << "ith i2: " << (uint64_t) util::louds::get_ith(sign_a, i2) << std::endl;
                 std::cout << "ith j2: " <<(uint64_t) util::louds::get_ith(sign_b, j2) << std::endl;*/
#endif
                rec_mult4(part_2, 5, a, c_a2, b, c_b2, level, max_level);
            }
        };

        template<class Matrix>
        static bool rec_mult4(partition &tgt, uint64_t gap, const Matrix &a, uint64_t &p_a, const Matrix &b,
                              uint64_t &p_b,
                              uint level, uint max_level) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
#if VERBOSE
            std::cout << "In A: Position= " <<  p_a << " Sign=" << (uint64_t) sign_a << std::endl;
            std::cout << "In B: Position= " <<  p_b << " Sign=" << (uint64_t) sign_b << std::endl;
#endif

            if (sign_a & 0x1) {
                sign = (((get_value(sign_a, 0) & get_value(sign_b, 0)) | (get_value(sign_a, 1) & get_value(sign_b, 2)))
                        << 1) +
                       (((get_value(sign_a, 0) & get_value(sign_b, 1)) | (get_value(sign_a, 1) & get_value(sign_b, 3)))
                        << 2) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 0)) | (get_value(sign_a, 3) & get_value(sign_b, 2)))
                        << 3) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 1)) | (get_value(sign_a, 3) & get_value(sign_b, 3)))
                        << 4);
                if (sign > 0) {
                    ++sign; //add the 1bit of the last interanal node
                    tgt.bv.from_sign(sign);
                    if (level <= max_level) tgt.nodes.push_back(0);
#if VERBOSE
                    std::cout << "Sign in last internal node: " << (uint64_t) sign << std::endl;
#endif
                    return true;
                }
#if VERBOSE
                std::cout << "No solution in last internal node" << std::endl;
#endif
                return false;
            }


            bool sol[4];
            partition part[4];
            uint64_t p_tgt = gap; //reserve the first 5 bits for the signature of the root

            uint64_t c_a[4], c_b[4];
            uint64_t n_a = a.children(sign_a);
            uint64_t n_b = b.children(sign_b);

            //avoid some child calls
            //A0 * B0 + A1 * B2
            //A0 * B1 + A1 * B3
            //A2 * B0 + A3 * B2
            //A2 * B1 + A3 * B3
            uint8_t t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                c_a[i - 1] = 0;
                if (sign_a & (0x1 << i)) {
                    if (sign_b & mult_col[i - 1]) {
                        c_a[i - 1] = a.child(sign_a, p_a, t, n_a);
                    }
                    ++t;
                } else {
                    c_a[i - 1] = 0;
                }
            }
            t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_b & (0x1 << i)) {
                    if (sign_a & mult_row[i - 1]) {
                        c_b[i - 1] = b.child(sign_b, p_b, t, n_b);
                    }
                    ++t;
                } else {
                    c_b[i - 1] = 0;
                }
            }


            //A0 * B0 + A1 * B2
#if VERBOSE
            std::cout << "Level = " << level << std::endl;
            std::cout << "A0 * B0 + A1 * B2" << std::endl;
#endif
            //{
            partition part_1, part_2;
            prepare4(c_a[0], c_b[0], c_a[1], c_b[2], part_1, part_2, a, b, level + 1, max_level);
            //prepare_old(0, 0, 1, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[0] = combine4(part_1, part_2, part[0], level + 1, max_level);
            //children += sol[0];
            //}

            //A0 * B1 + A1 * B3
#if VERBOSE
            std::cout << "Level = " << level << std::endl;
            std::cout << "A0 * B1 + A1 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.bv.clear();
            part_2.bv.clear();
            part_1.nodes.clear();
            part_2.nodes.clear();
            prepare4(c_a[0], c_b[1], c_a[1], c_b[3], part_1, part_2, a, b, level + 1, max_level);
            //prepare_old(0, 1, 1, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[1] = combine4(part_1, part_2, part[1], level + 1, max_level);
            //children += sol[1];
            //}

            //A2 * B0 + A3 * B2
#if VERBOSE
            std::cout << "Level = " << level << std::endl;
            std::cout << "A2 * B0 + A3 * B2" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.bv.clear();
            part_2.bv.clear();
            part_1.nodes.clear();
            part_2.nodes.clear();
            prepare4(c_a[2], c_b[0], c_a[3], c_b[2], part_1, part_2, a, b, level + 1, max_level);
            //prepare_old(2, 0, 3, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[2] = combine4(part_1, part_2, part[2], level + 1, max_level);
            //children += sol[2];
            //}
            //A2 * B1 + A3 * B3
#if VERBOSE
            std::cout << "Level = " << level << std::endl;
            std::cout << "A2 * B1 + A3 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.bv.clear();
            part_2.bv.clear();
            part_1.nodes.clear();
            part_2.nodes.clear();
            prepare4(c_a[2], c_b[1], c_a[3], c_b[3], part_1, part_2, a, b, level + 1, max_level);
            //prepare_old(2, 1, 3, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.bv.size() << std::endl;
                std::cout << "Part 2: " << part_2.bv.size() << std::endl;
#endif
            sol[3] = combine4(part_1, part_2, part[3], level + 1, max_level);
            //children += sol[3];
            //}

            sign = (sol[0] << 1) + (sol[1] << 2) + (sol[2] << 3) + (sol[3] << 4);
            if (!sign) return false; //If the tree is empty, we return false


            uint64_t bits_copy = part[0].bv.size() + part[1].bv.size() + part[2].bv.size() + part[3].bv.size();
            tgt.bv.resize(tgt.bv.size() + 5 + bits_copy);
            sdsl::bits::write_int(tgt.bv.data(), sign, gap - 5, 5);
            uint64_t p = gap;
            if (level <= max_level) tgt.nodes.push_back(bits_copy / 5);
            for (uint8_t i = 0; i < 4; ++i) {
                if (sol[i]) {
                    tgt.bv.copy_bits(p, part[i].bv, 0, part[i].bv.size());
                    if (level < max_level) {
                        tgt.nodes.push_back(part[i].nodes, 0, part[i].nodes.size());
                    }
                    p += part[i].bv.size();
                }
            }
            return true;
        }


        static bool combine(const bitmap &part_1, const bitmap &part_2,
                            bitmap &tgt, uint64_t &p_tgt) {
            if (part_1.empty() && part_2.empty()) return false;

            uint64_t p_1 = 0, p_2 = 0;
            if (part_2.empty()) {
                check_resize(p_tgt + part_1.size(), tgt);
                tgt.copy_bits(p_tgt, part_1, p_1, part_1.size());
                p_tgt += part_1.size();
                tgt.resize(p_tgt);
            } else if (part_1.empty()) {
                check_resize(p_tgt + part_2.size(), tgt);
                tgt.copy_bits(p_tgt, part_2, p_2, part_2.size());
                p_tgt += part_2.size();
                tgt.resize(p_tgt);
            } else {
                check_resize(p_tgt + part_1.size() + part_2.size(), tgt);
                rec_merge(tgt, p_tgt, part_1, p_1, part_2, p_2);
                //p_tgt += part_1.size() + part_2.size();
                tgt.resize(p_tgt);
            }
            return true;
        }


        /**
         *
         * @param p_a Parent in a
         * @param p_b Parent in b
         * @param i_a index in a
         * @param i_b index in b
         * @param c_a computed children in a
         * @param c_b computed children in b
         * @param k2_a k2_tree of a
         * @param k2_b k2_tree of b
         */
        template<class MatrixA, class MatrixB>
        static std::pair<uint64_t, uint64_t> mult_part(uint8_t sign_a, uint8_t sign_b, uint64_t n_a, uint64_t n_b,
                                                       uint64_t p_a, uint64_t p_b, uint64_t h_a, uint64_t h_b,
                                                       uint64_t i_a, uint64_t i_b,
                                                       std::array<uint64_t, 4> &c_a, std::array<uint64_t, 4> &c_b,
                                                       const MatrixA &k2_a, const MatrixB &k2_b,
                                                       bitmap &tgt) {
            //Compute the position of the children if they are not computed yet
            if (!c_a[i_a]) {
                c_a[i_a] = k2_a.child(sign_a, p_a, util::louds::get_ith(sign_a, i_a), n_a);
            } /*else {
                std::cout << "Reuse child A" << std::endl;
            }*/
            if (!c_b[i_b]) {
                c_b[i_b] = k2_b.child(sign_b, p_b, util::louds::get_ith(sign_b, i_b), n_b);
            } /*else {
                std::cout << "Reuse child B" << std::endl;
            }*/
            //Recursive step
            auto end = rec_mult5(tgt, 5, k2_a, c_a[i_a], k2_b, c_b[i_b]);
            //Update the position of the children if they are not computed yet
            if (end.first) {
                uint8_t sign_a_aux = (sign_a >> (i_a + 2)) << (i_a + 1);
                if (sign_a_aux) {
                    //If bits remain active, it looks for the next one
                    c_a[sdsl::bits::lo(sign_a_aux)] = end.first + 5;
                }
            }
            if (end.second) {
                uint8_t sign_b_aux = (sign_b >> (i_b + 2)) << (i_b + 1);
                if (sign_b_aux) {
                    c_b[sdsl::bits::lo(sign_b_aux)] = end.second + 5;
                }
            }
            return end;
        }

        template<class MatrixA, class MatrixB>
        static void prepare5(uint8_t sign_a, uint8_t sign_b, uint64_t n_a, uint64_t n_b,
                             uint64_t p_a, uint64_t p_b, uint64_t h_a, uint64_t h_b,
                             uint64_t i_a0, uint64_t i_b0, uint64_t i_a1, uint64_t i_b1,
                             uint64_t i_a2, uint64_t i_b2, uint64_t i_a3, uint64_t i_b3,
                             std::array<uint64_t, 4> &c_a, std::array<uint64_t, 4> &c_b,
                             const MatrixA &a, const MatrixB &b,
                             std::array<bitmap, 4> &parts, std::pair<uint64_t, uint64_t> &end) {
            std::pair<uint64_t, uint64_t> aux;
            if (get_value(sign_a, i_a0) && get_value(sign_b, i_b0)) {
                aux = mult_part(sign_a, sign_b, n_a, n_b, p_a, p_b, h_a, h_b,
                                i_a0, i_b0, c_a, c_b, a, b, parts[0]);
                if (i_a0 == h_a) end.first = aux.first;
                if (i_b0 == h_b) end.second = aux.second;
            }
            if (get_value(sign_a, i_a1) && get_value(sign_b, i_b1)) {
                aux = mult_part(sign_a, sign_b, n_a, n_b, p_a, p_b, h_a, h_b,
                                i_a1, i_b1, c_a, c_b, a, b, parts[1]);
                if (i_a1 == h_a) end.first = aux.first;
                if (i_b1 == h_b) end.second = aux.second;
            }
            if (get_value(sign_a, i_a2) && get_value(sign_b, i_b2)) {
                aux = mult_part(sign_a, sign_b, n_a, n_b, p_a, p_b, h_a, h_b,
                                i_a2, i_b2, c_a, c_b, a, b, parts[2]);
                if (i_a2 == h_a) end.first = aux.first;
                if (i_b2 == h_b) end.second = aux.second;
            }
            if (get_value(sign_a, i_a3) && get_value(sign_b, i_b3)) {
                aux = mult_part(sign_a, sign_b, n_a, n_b, p_a, p_b, h_a, h_b,
                                i_a3, i_b3, c_a, c_b, a, b, parts[3]);
                if (i_a3 == h_a) end.first = aux.first;
                if (i_b3 == h_b) end.second = aux.second;
            }
        };


        template<class MatrixA, class MatrixB>
        static std::pair<uint64_t, uint64_t> rec_mult5(bitmap &tgt, uint64_t gap,
                                                       const MatrixA &a, uint64_t &p_a, const MatrixB &b, uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
#if VERBOSE
            std::cout << "In A: Position= " <<  p_a << " Sign=" << (uint64_t) sign_a << std::endl;
            std::cout << "In B: Position= " <<  p_b << " Sign=" << (uint64_t) sign_b << std::endl;
#endif

            if (sign_a & 0x1) {
                sign = (((get_value(sign_a, 0) & get_value(sign_b, 0)) | (get_value(sign_a, 1) & get_value(sign_b, 2)))
                        << 1) +
                       (((get_value(sign_a, 0) & get_value(sign_b, 1)) | (get_value(sign_a, 1) & get_value(sign_b, 3)))
                        << 2) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 0)) | (get_value(sign_a, 3) & get_value(sign_b, 2)))
                        << 3) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 1)) | (get_value(sign_a, 3) & get_value(sign_b, 3)))
                        << 4);
                if (sign > 0) {
                    ++sign; //add the 1bit of the last internal node
                    tgt.from_sign(sign);
#if VERBOSE
                    std::cout << "Sign in last internal node: " << (uint64_t) sign << std::endl;
#endif
                }
#if VERBOSE
                std::cout << "No solution in last internal node" << std::endl;
#endif
                return {p_a, p_b};
            }


            uint8_t sol[4];
            uint64_t p_tgt = gap; //reserve the first 5 bits for the signature of the root

            std::array<uint64_t, 4> c_a, c_b;
            for (uint8_t i = 0; i < 4; ++i) {
                c_a[i] = 0;
                c_b[i] = 0;
            }
            c_a[sdsl::bits::lo(sign_a >> 1)] = p_a + 5;
            c_b[sdsl::bits::lo(sign_b >> 1)] = p_b + 5;

            std::pair<uint64_t, uint64_t> end{0, 0};
            std::array<bitmap, 4> parts;
            uint64_t n_a = a.children(sign_a);
            uint64_t n_b = b.children(sign_b);
            uint64_t h_a = sdsl::bits::hi(sign_a >> 1);
            uint64_t h_b = sdsl::bits::hi(sign_b >> 1);


            prepare5(sign_a, sign_b, n_a, n_b, p_a, p_b, h_a, h_b, 0, 0, 0, 1, 1, 2, 1, 3,
                     c_a, c_b, a, b, parts, end);
            sol[0] = combine(parts[0], parts[2], tgt, p_tgt);
            sol[1] = combine(parts[1], parts[3], tgt, p_tgt);

            parts[0].clear();
            parts[1].clear();
            parts[2].clear();
            parts[3].clear();

            prepare5(sign_a, sign_b, n_a, n_b, p_a, p_b, h_a, h_b, 2, 0, 2, 1, 3, 2, 3, 3,
                     c_a, c_b, a, b, parts, end);
            sol[2] = combine(parts[0], parts[2], tgt, p_tgt);
            sol[3] = combine(parts[1], parts[3], tgt, p_tgt);

            sign = (sol[0] << 1) + (sol[1] << 2) + (sol[2] << 3) + (sol[3] << 4);
            if (!sign) return end; //If the tree is empty, we return false
            sdsl::bits::write_int(tgt.data(), sign, gap - 5, 5);
            return end;
        }


        static bool rec_mult(bitmap &tgt, uint64_t gap, const k2_tree<> &a, uint64_t &p_a, const k2_tree<> &b,
                             uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
#if VERBOSE
            std::cout << "In A: Position= " <<  p_a << " Sign=" << (uint64_t) sign_a << std::endl;
            std::cout << "In B: Position= " <<  p_b << " Sign=" << (uint64_t) sign_b << std::endl;
#endif

            if (sign_a & 0x1) {
                sign = (((get_value(sign_a, 0) & get_value(sign_b, 0)) | (get_value(sign_a, 1) & get_value(sign_b, 2)))
                        << 1) +
                       (((get_value(sign_a, 0) & get_value(sign_b, 1)) | (get_value(sign_a, 1) & get_value(sign_b, 3)))
                        << 2) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 0)) | (get_value(sign_a, 3) & get_value(sign_b, 2)))
                        << 3) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 1)) | (get_value(sign_a, 3) & get_value(sign_b, 3)))
                        << 4);
                if (sign > 0) {
                    ++sign; //add the 1bit of the last interanal node
                    tgt.from_sign(sign);
#if VERBOSE
                    std::cout << "Sign in last internal node: " << (uint64_t) sign << std::endl;
#endif
                    return true;
                }
#if VERBOSE
                std::cout << "No solution in last internal node" << std::endl;
#endif
                return false;
            }


            uint8_t sol[4];
            uint64_t p_tgt = gap; //reserve the first 5 bits for the signature of the root

            uint64_t c_a[4], c_b[4];
            uint64_t n_a = a.children(sign_a);
            uint64_t n_b = b.children(sign_b);

            uint8_t t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                c_a[i - 1] = 0;
                if (sign_a & (0x1 << i)) {
                    if (sign_b & mult_col[i - 1]) {
                        c_a[i - 1] = a.child(sign_a, p_a, t, n_a);
                    }
                    ++t;
                } else {
                    c_a[i - 1] = 0;
                }
            }
            t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_b & (0x1 << i)) {
                    if (sign_a & mult_row[i - 1]) {
                        c_b[i - 1] = b.child(sign_b, p_b, t, n_b);
                    }
                    ++t;
                } else {
                    c_b[i - 1] = 0;
                }
            }
            /*uint8_t t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_a & (0x1 << i)){
                    c_a[i-1] = a.child(sign_a, p_a, t++, n_a);
                } else {
                    c_a[i-1] = 0;
                }
            }
            t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_b & (0x1 << i)){
                    c_b[i-1] = b.child(sign_b, p_b, t++, n_b);
                } else {
                    c_b[i-1] = 0;
                }
            }*/

            //A0 * B0 + A1 * B2
#if VERBOSE
            std::cout << "A0 * B0 + A1 * B2" << std::endl;
#endif
            //{
            bitmap part_1, part_2;
            prepare(c_a[0], c_b[0], c_a[1], c_b[2], part_1, part_2, a, b);
            //prepare_old(0, 0, 1, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[0] = combine(part_1, part_2, tgt, p_tgt);
            //}

            //A0 * B1 + A1 * B3
#if VERBOSE
            std::cout << "A0 * B1 + A1 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.clear();
            part_2.clear();
            prepare(c_a[0], c_b[1], c_a[1], c_b[3], part_1, part_2, a, b);
            //prepare_old(0, 1, 1, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[1] = combine(part_1, part_2, tgt, p_tgt);
            //}

            //A2 * B0 + A3 * B2
#if VERBOSE
            std::cout << "A2 * B0 + A3 * B2" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.clear();
            part_2.clear();
            prepare(c_a[2], c_b[0], c_a[3], c_b[2], part_1, part_2, a, b);
            //prepare_old(2, 0, 3, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[2] = combine(part_1, part_2, tgt, p_tgt);
            //}
            //A2 * B1 + A3 * B3
#if VERBOSE
            std::cout << "A2 * B1 + A3 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.clear();
            part_2.clear();
            prepare(c_a[2], c_b[1], c_a[3], c_b[3], part_1, part_2, a, b);
            //prepare_old(2, 1, 3, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[3] = combine(part_1, part_2, tgt, p_tgt);
            //}

            if (p_tgt == gap) return false; //If the tree is empty, we return false
            //if(!sol[0] && !sol[1] && !sol[2] && !sol[3]) return false;

            sign = (sol[0] << 1) + (sol[1] << 2) + (sol[2] << 3) + (sol[3] << 4);
            sdsl::bits::write_int(tgt.data(), sign, gap - 5, 5);
            return true;
        }


        //Adapter that avoids the same functionality to be implemented twice for k2_tree and bitmap
        struct bitmap_matrix {
            static constexpr uint64_t node_length = 5;

            bitmap bv;

            bitmap_matrix () {
                bv = bitmap();
            }

            bitmap_matrix(bitmap_matrix &&o)
                : bv(std::move(o.bv)) {
            } // bv → this->m_bv, no al original

            bitmap_matrix &operator=(bitmap_matrix &&o) {
                if (this != &o) bv = std::move(o.bv);
                return *this;
            }

            ~bitmap_matrix() = default;

            bitmap_matrix(const bitmap_matrix &) = delete;

            bitmap_matrix &operator=(const bitmap_matrix &) = delete;

            uint64_t size() const {return bv.size();}
            bool empty() const { return bv.empty(); }
            void clear() { bv.clear(); }

            // --- navegación k²-tree ---

            /*inline uint8_t read_louds(uint64_t v) const {
                return sdsl::bits::read_int(m_bv.data() + (v >> 6), v & 0x3F, node_length);
            }


            inline bool is_leaf(uint64_t v) const {
                return (v % node_length);
            }*/

            inline bool is_last_internal(uint8_t louds) const {
                return (louds & 0x1);
            }

            uint64_t children(uint8_t louds) const {
                return util::louds::children(louds);
            }

            uint64_t child(uint8_t louds, uint64_t v, uint8_t t, uint8_t c) const {
                if (is_last_internal(louds)) return v + sdsl::bits::sel(louds, t + 1);
                if (t == 1) return v + node_length;
                auto fd = cds::fwdblock_delta(&bv, v, c - (t - 1), -1, bv.size());
                return fd.j + node_length;
            }

            std::pair<uint64_t, uint64_t> range_leaves(uint8_t louds, uint64_t v) const {
                if (is_last_internal(louds)) return {v, v + node_length - 1};
                auto fd = cds::fwdblock_delta(&bv, v, 0, -1, bv.size());
                return {v, fd.j + node_length - 1};
            }
        };


        //deberia devolver a posicion do ultimo nodo
        template<class Matrix>
        static uint64_t rec_clos(bitmap &tgt, uint64_t gap, const Matrix &m, uint64_t p) {
            uint8_t sign, sol = 0;
            sign = read_louds(m.bv, p);

            if (sign & 0x1) {
                sol =   ((get_value(sign, 0) | (get_value(sign, 1) & get_value(sign, 2))) << 1) +
                        (get_value(sign, 1) << 2) +
                        (get_value(sign, 2) << 3) +
                        ((get_value(sign, 3) | (get_value(sign, 2) & get_value(sign, 1))) << 4);
                if (sol > 0) {
                    ++sol; //add the 1bit of the last internal node
                    tgt.from_sign(sol);
                }
                return p; //If the node is a leaf, we return its position
            }

            uint64_t n = m.children(sign);
            uint64_t last = 0;
            std::array<bitmap_matrix, 4> sol1, sol2; //sol1: first stage A', sol2: second stage A''
            std::array<uint64_t, 4> c_m; //To store the position of the children of A
            for (uint i = 1; i < 4; ++i) {
                c_m[i] = 0;
            }
            c_m[0] = p + 5; //the first child is always the next one

            uint64_t p_a, p_b, p_tgt, t = 1, t_1 = 0;

            // FIRST STAGE
            //A'[0] = A[0]^+
            if (get_value(sign, 0)) {
                //c_m[1] = rec_clos(sol1[0].bv, 5, m, c_m[0]) + 5;
                rec_clos(sol1[0].bv, 5, m, c_m[0]);
                ++t;
            } else {
                c_m[1] = c_m[0];
            }
            //A'[1] = A[1] + A'[0] * A[1]
            if (get_value(sign, 1)) {
                //A'[0] is empty => A'[1] = A[1], so we keep A'[1] as empty
                //check it in second step as A[1] exists and A'[1] is empty => A'[1] = A[1]
                if (!sol1[0].empty()) {
                    if (!c_m[1]) c_m[1] = m.child(sign, p, t, n); //costly step
                    p_a = 0;
                    p_b = c_m[1];
                    bitmap_matrix aux;
                    auto end = rec_mult5(aux.bv, 5, sol1[0], p_a, m, p_b);
                    if (!aux.empty()) {
                        //if aux empty => A'[1] = A[1], so we keep A'[1] as empty (check it in second step)
                        p_tgt = 0, p_a = c_m[1], p_b = 0;
                        rec_msum_checksize(sol1[1].bv, p_tgt, m, p_a, aux, p_b);
                        //c_m[2] = p_a + 5;
                    } else {
                        // after multiplication, in some cases, we can get the last position of A[1]
                        //if (end.second) c_m[2] = end.second + 5;
                    }
                }
                t_1 = t;
                ++t;
            } else {
                c_m[2] = c_m[1];
            }

            //A'[2] = A[2] + A[2] * A'[0]
            if (get_value(sign, 2)) {
                //A'[0] is empty => A'[2] = A[2], so we keep A'[2] as empty
                //check it in second step as A[2] exists and A'[2] is empty => A'[2] = A[2]
                if (!sol1[0].empty()) {
                    if (!c_m[2]) c_m[2] = m.child(sign, p, t, n); //costly step
                    p_a = c_m[2];
                    p_b = 0;
                    bitmap_matrix aux;
                    auto end = rec_mult5(aux.bv, 5, m, p_a, sol1[0], p_b);
                    if (!aux.empty()) {
                        //if aux empty => A'[2] = A[2], so we keep A'[2] as empty (check it in second step)
                        p_tgt = 0, p_a = c_m[2], p_b = 0;
                        rec_msum_checksize(sol1[2].bv, p_tgt, m, p_a, aux, p_b);
                        //c_m[3] = p_a + 5;
                    } else {
                        // after multiplication, in some cases, we can get the last position of A[1]
                       // if (end.first) c_m[3] = end.first + 5;
                    }
                }
                ++t;
            } else {
                c_m[3] = c_m[2];
            }


            //A'[3] = A[3] + A'[2] * A[1]
            // the second operand is not empty
            if ((!sol1[2].empty() || get_value(sign, 2)) && get_value(sign, 1)) {
                bitmap_matrix aux;
                if (sol1[2].empty()) {
                    //A'[2] = A[2], so we compute A[2] * A[1]
                    if (!c_m[1]) c_m[1] = m.child(sign, p, t_1, n); //costly step
                    if (!c_m[2]) c_m[2] = m.child(sign, p, t_1 + 1, n); //costly step
                    p_a = c_m[2];
                    p_b = c_m[1];
                    rec_mult5(aux.bv, 5, m, p_a, m, p_b);
                } else {
                    //A'[2] is not empty, so we compute A'[2] * A[1]
                    if (!c_m[1]) c_m[1] = m.child(sign, p, t_1, n); //costly step
                    p_a = 0;
                    p_b = c_m[1];
                    rec_mult5(aux.bv, 5, sol1[2], p_a, m, p_b);
                }
                if (!aux.empty()) {
                    //otherwise A'[3] = A[3], so we keep A'[3] as empty (check it in second step)
                    if (get_value(sign, 3)) {
                        if (!c_m[3]) c_m[3] = m.child(sign, p, t, n); //costly step
                        p_tgt = 0, p_a = c_m[3], p_b = 0;
                        rec_msum_checksize(sol1[3].bv, p_tgt, m, p_a, aux, p_b);
                        last = p_a;
                    } else {
                        sol1[3] = std::move(aux);
                    }
                }
            }

            //SECOND STAGE
            uint8_t shared = 0; // A''[i] = A'[i] if shared[2*i+1], A''[i] = A[i] if shared[2*i]
            //A''[3] = (A'[3])^+
            if (!sol1[3].empty()) {
                rec_clos(sol2[3].bv, 5, sol1[3], 0);
            } else if (get_value(sign, 3)) {
                if (!c_m[3]) c_m[3] = m.child(sign, p, t, n); //costly step
                rec_clos(sol2[3].bv, 5, m, c_m[3]);
            }

            //A''[1] = A'[1] + A'[1] * A''[3]
            // check if we need to do a multiplication
            if ((!sol1[1].empty() || get_value(sign, 1)) && !sol2[3].empty()) {
                bitmap_matrix aux;
                if (sol1[1].empty()) {
                    if (!c_m[1]) c_m[1] = m.child(sign, p, t, n); //costly step
                    p_a = c_m[1]; p_b = 0;
                    rec_mult5(aux.bv, 5, m, p_a, sol2[3], p_b);
                } else {
                    p_a = p_b = 0;
                    rec_mult5(aux.bv, 5, sol1[1], p_a, sol2[3], p_b);
                }
                if (!aux.empty()) {
                    //add A'[1] to the multiplication result
                    if (sol1[1].empty()) {
                        if (!c_m[1]) c_m[1] = m.child(sign, p, t, n); //costly step
                        p_tgt = p_b = 0;
                        p_a = c_m[1];
                        rec_msum_checksize(sol2[1].bv, p_tgt, m, p_a, aux, p_b);
                    } else {
                        p_tgt = p_a = p_b = 0;
                        rec_msum_checksize(sol2[1].bv, p_tgt, sol1[1], p_a, aux, p_b);
                    }
                } else {
                    //A''[1] = A'[1] or A[1]?
                    if (sol1[1].empty()) {
                        if (get_value(sign, 1)) {
                            //A''[1] = A[1]
                            shared |= 4; //A''[1] is shared and is A[1]
                        }
                    } else {
                        //A''[1] = A'[1]
                        shared |= 8; //A''[1] is shared and is A'[1]
                    }
                }
            } else {
                //A''[1] = A'[1] or A[1]?
                if (sol1[1].empty()) {
                    if (get_value(sign, 1)) {
                        //A''[1] = A[1]
                        shared |= 4; //A''[1] is shared and is A[1]
                    }
                } else {
                    //A''[1] = A'[1]
                    shared |= 8; //A''[1] is shared and is A'[1]
                }
            }

            //A''[2] = A'[2] + A''[3] * A'[2]
            // check if we need to do a multiplication
            if ((!sol1[2].empty() || get_value(sign, 2)) && !sol2[3].empty()) {
                bitmap_matrix aux;
                if (sol1[2].empty()) {
                    p_a = 0;
                    if (!c_m[2]) c_m[2] = m.child(sign, p, t_1 + 1, n); //costly step
                    p_b = c_m[2];
                    rec_mult5(aux.bv, 5, sol2[3], p_a, m, p_b);
                } else {
                    p_a = p_b = 0;
                    rec_mult5(aux.bv, 5, sol2[3], p_a, sol1[2], p_b);
                }
                if (!aux.empty()) {
                    //add A'[2] to the multiplication result
                    if (sol1[2].empty()) {
                        p_tgt = p_b = 0;
                        if (!c_m[2]) c_m[2] = m.child(sign, p, t_1 + 1, n); //costly step
                        p_a = c_m[2];
                        rec_msum_checksize(sol2[2].bv, p_tgt, m, p_a, aux, p_b);
                    } else {
                        p_tgt = p_a = p_b = 0;
                        rec_msum_checksize(sol2[2].bv, p_tgt, sol1[2], p_a, aux, p_b);
                    }
                } else {
                    //A''[2] = A'[2] or A[2]?
                    if (sol1[2].empty()) {
                        if (get_value(sign, 2)) {
                            //A''[2] = A[2]
                            shared |= 16; //A''[2] is shared and is A[2]
                        }
                    } else {
                        //A''[2] = A'[2]
                        shared |= 32; //A''[2] is shared and is A'[2]
                    }
                }
            } else {
                //A''[2] = A'[2] or A[2]?
                if (sol1[2].empty()) {
                    if (get_value(sign, 2)) {
                        //A''[2] = A[2]
                        shared |= 16; //A''[2] is shared and is A[2]
                    }
                } else {
                    //A''[2] = A'[2]
                    shared |= 32; //A''[2] is shared and is A'[2]
                }
            }

            //A''[0] = A'[0] + A'[1] * A''[2]
            // A''[2] may be materialized in sol2[2] or shared with A'[2]
            // (shared&32) or A[2] (shared&16). In the shared cases sol2[2] is empty
            // but A''[2] is logically non-empty and must still be used as operand.
            if ((!sol1[1].empty() || get_value(sign, 1)) &&
                (!sol2[2].empty() || (shared & 0x30))) {
                bitmap_matrix aux;
                p_a = p_b = 0;
                if (sol1[1].empty()) {
                    if (!c_m[1]) c_m[1] = m.child(sign, p, t, n); //costly step
                    p_a = c_m[1];
                    if (!sol2[2].empty()) {
                        rec_mult5(aux.bv, 5, m, p_a, sol2[2], p_b);
                    } else if (shared & 0x20) { //A''[2] = A'[2]
                        rec_mult5(aux.bv, 5, m, p_a, sol1[2], p_b);
                    } else { //A''[2] = A[2]
                        if (!c_m[2]) c_m[2] = m.child(sign, p, util::louds::get_ith(sign, 2), n); //costly step
                        p_b = c_m[2];
                        rec_mult5(aux.bv, 5, m, p_a, m, p_b);
                    }
                } else {
                    if (!sol2[2].empty()) {
                        rec_mult5(aux.bv, 5, sol1[1], p_a, sol2[2], p_b);
                    } else if (shared & 0x20) { //A''[2] = A'[2]
                        rec_mult5(aux.bv, 5, sol1[1], p_a, sol1[2], p_b);
                    } else { //A''[2] = A[2]
                        if (!c_m[2]) c_m[2] = m.child(sign, p, util::louds::get_ith(sign, 2), n); //costly step
                        p_b = c_m[2];
                        rec_mult5(aux.bv, 5, sol1[1], p_a, m, p_b);
                    }
                }
                if (!aux.empty()) {
                    //add A'[0] to the multiplication result
                    if (sol1[0].empty()) {
                        //A'[0] (=A[0]^+) empty means A[0] empty: nothing to add.
                        sol2[0] = std::move(aux);
                    } else {
                        p_tgt = p_a = p_b = 0;
                        rec_msum_checksize(sol2[0].bv, p_tgt, sol1[0], p_a, aux, p_b);
                    }
                } else {
                    //A''[0] = A'[0]
                    sol2[0] = std::move(sol1[0]); //note: sol1[0] is not needed anymore
                }
            } else {
                //A''[0] = A'[0]
                sol2[0] = std::move(sol1[0]); //note: sol1[0] is not needed anymore
            }

            //Copy the bits to tgt (first three elements)
            p_tgt = gap; //10 (the first call) or 5 (any recursive call)

            //A''[0] is not empty => copy A''[0]
            if (!sol2[0].empty()) {
                check_resize(p_tgt + sol2[0].size(), tgt);
                tgt.copy_bits(p_tgt, sol2[0].bv, 0, sol2[0].size());
                p_tgt += sol2[0].size();
                sol |= 2;
            }

            //A''[1] and A''[2] may be empty because they are shared,
            //but they are logically non-empty and must be copied as well
            for (uint i = 1; i < 3; ++i) {
                if (!sol2[i].empty()) {
                    check_resize(p_tgt + sol2[i].size(), tgt);
                    tgt.copy_bits(p_tgt, sol2[i].bv, 0, sol2[i].size());
                    p_tgt += sol2[i].size();
                    sol |= (1 << (i + 1));
                } else if (shared & (1 << 2 * i)) {
                    //A''[i] = A[i]
                    auto ith = util::louds::get_ith(sign, i);
                    auto beg = m.child(sign, p, ith, n);
                    auto end = m.child(sign, p, ith+1, n );
                    //if (!c_m[i]) c_m[i] = m.child(sign, p, util::louds::get_ith(sign, i), n); //costly step
                    //if (!c_m[i + 1]) c_m[i + 1] = m.child(sign, p, util::louds::get_ith(sign, i + 1), n); //costly step
                    check_resize(p_tgt + end - beg, tgt);
                    tgt.copy_bits(p_tgt, m.bv, beg, end - beg);
                    p_tgt += end - beg;
                    sol |= (1 << (i + 1));
                } else if (shared & (1 << (2 * i + 1))) {
                    //A''[i] = A'[i]
                    check_resize(p_tgt + sol1[i].size(), tgt);
                    tgt.copy_bits(p_tgt, sol1[i].bv, 0, sol1[i].size());
                    p_tgt += sol1[i].size();
                    sol |= (1 << (i + 1));
                }
            }

            //A''[3] is not empty => copy A''[3]
            if (!sol2[3].empty()) {
                check_resize(p_tgt + sol2[3].size(), tgt);
                tgt.copy_bits(p_tgt, sol2[3].bv, 0, sol2[3].size());
                sol |= 16;
            }
            if (!sol) return 0; //If the tree is empty, we return false
            sdsl::bits::write_int(tgt.data(), sol, gap - 5, 5);
            return last;
        }

                //deberia devolver a posicion do ultimo nodo
        template<class Matrix>
        static uint64_t rec_clos_opt(bitmap &tgt, uint64_t gap, const Matrix &m, uint64_t p) {
            uint8_t sign, sol = 0;
            sign = read_louds(m.bv, p);

            if (sign & 0x1) {
                sol =   ((get_value(sign, 0) | (get_value(sign, 1) & get_value(sign, 2))) << 1) +
                        (get_value(sign, 1) << 2) +
                        (get_value(sign, 2) << 3) +
                        ((get_value(sign, 3) | (get_value(sign, 2) & get_value(sign, 1))) << 4);
                if (sol > 0) {
                    ++sol; //add the 1bit of the last internal node
                    tgt.from_sign(sol);
                }
                return p; //If the node is a leaf, we return its position
            }

            uint64_t n = m.children(sign);
            uint64_t last = 0;
            std::array<bitmap_matrix, 4> sol1, sol2; //sol1: first stage A', sol2: second stage A''
            std::array<uint64_t, 4> c_m = {0, 0, 0, 0}; //start positions of A's children (0 = unknown)
            c_m[0] = p + 5; //the first child is always the next one

            uint64_t p_a, p_b, p_tgt;
            uint8_t shared = 0; // A''[q]=A'[q] if shared[2q+1], A''[q]=A[q] if shared[2q]

            // Lazily resolve (and cache) the start position of quadrant q.
            auto child_of = [&](uint q) -> uint64_t {
                if (!c_m[q]) c_m[q] = m.child(sign, p, util::louds::get_ith(sign, q), n);
                return c_m[q];
            };

            // When no multiplication adds to A''[q] (q in {1,2}), pick whether it is
            // shared with A[q] (sol1[q] empty) or with A'[q].
            auto mark_shared = [&](uint q) {
                if (sol1[q].empty()) {
                    if (get_value(sign, q)) shared |= (1 << (2 * q));   // A''[q] = A[q]
                } else {
                    shared |= (1 << (2 * q + 1));                       // A''[q] = A'[q]
                }
            };

            // FIRST STAGE
            //A'[0] = A[0]^+
            if (get_value(sign, 0)) {
                auto l0 = rec_clos_opt(sol1[0].bv, 5, m, c_m[0]);
                if (l0) c_m[1] = l0 + 5;
            } else {
                c_m[1] = c_m[0];
            }
            //A'[1] = A[1] + A'[0] * A[1]
            if (get_value(sign, 1)) {
                //A'[0] empty => A'[1] = A[1]; keep sol1[1] empty (resolved in 2nd stage)
                if (!sol1[0].empty()) {
                    p_a = 0;
                    p_b = child_of(1);
                    bitmap_matrix aux;
                    auto end = rec_mult5(aux.bv, 5, sol1[0], p_a, m, p_b);
                    if (!aux.empty()) {
                        p_tgt = 0, p_a = c_m[1], p_b = 0;
                        rec_msum_checksize(sol1[1].bv, p_tgt, m, p_a, aux, p_b);
                        c_m[2] = p_a;
                    } else if (end.second) {
                        c_m[2] = end.second + 5;
                    }
                }
            } else {
                c_m[2] = c_m[1];
            }

            //A'[2] = A[2] + A[2] * A'[0]
            if (get_value(sign, 2)) {
                //A'[0] empty => A'[2] = A[2]; keep sol1[2] empty (resolved in 2nd stage)
                if (!sol1[0].empty()) {
                    p_a = child_of(2);
                    p_b = 0;
                    bitmap_matrix aux;
                    auto end = rec_mult5(aux.bv, 5, m, p_a, sol1[0], p_b);
                    if (!aux.empty()) {
                        p_tgt = 0, p_a = c_m[2], p_b = 0;
                        rec_msum_checksize(sol1[2].bv, p_tgt, m, p_a, aux, p_b);
                        c_m[3] = p_a;
                    } else if (end.first) {
                        c_m[3] = end.first + 5;
                    }
                }
            } else {
                c_m[3] = c_m[2];
            }


            //A'[3] = A[3] + A'[2] * A[1]
            // the second operand is not empty
            if ((!sol1[2].empty() || get_value(sign, 2)) && get_value(sign, 1)) {
                bitmap_matrix aux;
                if (sol1[2].empty()) {
                    //A'[2] = A[2] => compute A[2] * A[1]
                    p_a = child_of(2);
                    p_b = child_of(1);
                    rec_mult5(aux.bv, 5, m, p_a, m, p_b);
                } else {
                    //A'[2] non-empty => compute A'[2] * A[1]
                    p_a = 0;
                    p_b = child_of(1);
                    rec_mult5(aux.bv, 5, sol1[2], p_a, m, p_b);
                }
                if (!aux.empty()) {
                    //otherwise A'[3] = A[3], so we keep A'[3] as empty (check it in second step)
                    if (get_value(sign, 3)) {
                        p_tgt = 0, p_a = child_of(3), p_b = 0;
                        rec_msum_checksize(sol1[3].bv, p_tgt, m, p_a, aux, p_b);
                        last = p_a - 5;
                    } else {
                        sol1[3] = std::move(aux);
                    }
                }
            }

            //SECOND STAGE
            //A''[3] = (A'[3])^+
            if (!sol1[3].empty()) {
                rec_clos_opt(sol2[3].bv, 5, sol1[3], 0);
            } else if (get_value(sign, 3)) {
                last = rec_clos_opt(sol2[3].bv, 5, m, child_of(3));
            }

            //A''[1] = A'[1] + A'[1] * A''[3]
            // check if we need to do a multiplication
            if ((!sol1[1].empty() || get_value(sign, 1)) && !sol2[3].empty()) {
                bitmap_matrix aux;
                if (sol1[1].empty()) {
                    p_a = child_of(1); p_b = 0;
                    auto end = rec_mult5(aux.bv, 5, m, p_a, sol2[3], p_b);
                    if (end.first) c_m[2] = end.first + 5;
                } else {
                    p_a = p_b = 0;
                    rec_mult5(aux.bv, 5, sol1[1], p_a, sol2[3], p_b);
                }
                if (!aux.empty()) {
                    //add A'[1] to the multiplication result
                    if (sol1[1].empty()) {
                        p_tgt = p_b = 0;
                        p_a = child_of(1);
                        rec_msum_checksize(sol2[1].bv, p_tgt, m, p_a, aux, p_b);
                        c_m[2] = p_a;
                    } else {
                        p_tgt = p_a = p_b = 0;
                        rec_msum_checksize(sol2[1].bv, p_tgt, sol1[1], p_a, aux, p_b);
                    }
                } else {
                    mark_shared(1);
                }
            } else {
                mark_shared(1);
            }

            //A''[2] = A'[2] + A''[3] * A'[2]
            // check if we need to do a multiplication
            if ((!sol1[2].empty() || get_value(sign, 2)) && !sol2[3].empty()) {
                bitmap_matrix aux;
                if (sol1[2].empty()) {
                    p_a = 0;
                    p_b = child_of(2);
                    auto end = rec_mult5(aux.bv, 5, sol2[3], p_a, m, p_b);
                    if (end.second) c_m[3] = end.second + 5;
                } else {
                    p_a = p_b = 0;
                    rec_mult5(aux.bv, 5, sol2[3], p_a, sol1[2], p_b);
                }
                if (!aux.empty()) {
                    //add A'[2] to the multiplication result
                    if (sol1[2].empty()) {
                        p_tgt = p_b = 0;
                        p_a = child_of(2);
                        rec_msum_checksize(sol2[2].bv, p_tgt, m, p_a, aux, p_b);
                        c_m[3] = p_a;
                    } else {
                        p_tgt = p_a = p_b = 0;
                        rec_msum_checksize(sol2[2].bv, p_tgt, sol1[2], p_a, aux, p_b);
                    }
                } else {
                    mark_shared(2);
                }
            } else {
                mark_shared(2);
            }

            //A''[0] = A'[0] + A'[1] * A''[2]
            // A''[2] may be materialized in sol2[2] or shared with A'[2]
            // (shared&32) or A[2] (shared&16). In the shared cases sol2[2] is empty
            // but A''[2] is logically non-empty and must still be used as operand.
            if ((!sol1[1].empty() || get_value(sign, 1)) &&
                (!sol2[2].empty() || (shared & 0x30))) {
                bitmap_matrix aux;
                p_a = p_b = 0;
                if (sol1[1].empty()) {
                    p_a = child_of(1);
                    if (!sol2[2].empty()) {
                        auto end = rec_mult5(aux.bv, 5, m, p_a, sol2[2], p_b);
                        if (end.first) c_m[2] = end.first + 5;
                    } else if (shared & 0x20) { //A''[2] = A'[2]
                        auto end = rec_mult5(aux.bv, 5, m, p_a, sol1[2], p_b);
                        if (end.first) c_m[2] = end.first + 5;
                    } else { //A''[2] = A[2]
                        p_b = child_of(2);
                        auto end = rec_mult5(aux.bv, 5, m, p_a, m, p_b);
                        if (end.second) c_m[3] = end.second + 5;
                    }
                } else {
                    if (!sol2[2].empty()) {
                        rec_mult5(aux.bv, 5, sol1[1], p_a, sol2[2], p_b);
                    } else if (shared & 0x20) { //A''[2] = A'[2]
                        rec_mult5(aux.bv, 5, sol1[1], p_a, sol1[2], p_b);
                    } else { //A''[2] = A[2]
                        p_b = child_of(2);
                        auto end = rec_mult5(aux.bv, 5, sol1[1], p_a, m, p_b);
                        if (end.second) c_m[3] = end.second + 5;
                    }
                }
                if (!aux.empty()) {
                    //add A'[0] to the multiplication result
                    if (sol1[0].empty()) {
                        //A'[0] (=A[0]^+) empty means A[0] empty: nothing to add.
                        sol2[0] = std::move(aux);
                    } else {
                        p_tgt = p_a = p_b = 0;
                        rec_msum_checksize(sol2[0].bv, p_tgt, sol1[0], p_a, aux, p_b);
                    }
                } else {
                    //A''[0] = A'[0]
                    sol2[0] = std::move(sol1[0]); //note: sol1[0] is not needed anymore
                }
            } else {
                //A''[0] = A'[0]
                sol2[0] = std::move(sol1[0]); //note: sol1[0] is not needed anymore
            }

            //Copy the bits to tgt (first three elements)
            p_tgt = gap; //10 (the first call) or 5 (any recursive call)

            //A''[0] is not empty => copy A''[0]
            if (!sol2[0].empty()) {
                check_resize(p_tgt + sol2[0].size(), tgt);
                tgt.copy_bits(p_tgt, sol2[0].bv, 0, sol2[0].size());
                p_tgt += sol2[0].size();
                sol |= 2;
            }

            //A''[1] and A''[2] may be empty because they are shared,
            //but they are logically non-empty and must be copied as well
            for (uint i = 1; i < 3; ++i) {
                if (!sol2[i].empty()) {
                    check_resize(p_tgt + sol2[i].size(), tgt);
                    tgt.copy_bits(p_tgt, sol2[i].bv, 0, sol2[i].size());
                    p_tgt += sol2[i].size();
                    sol |= (1 << (i + 1));
                } else if (shared & (1 << (2 * i))) {
                    //A''[i] = A[i]: copy A[i]'s subtree straight from m
                    uint8_t ith = util::louds::get_ith(sign, i);
                    uint64_t beg = child_of(i);
                    uint64_t end;
                    if (ith < n) {
                        //the next present quadrant after i marks the end of A[i]
                        uint8_t sign_aux = (sign >> (i + 2)) << (i + 1);
                        uint8_t j = sdsl::bits::lo(sign_aux);
                        end = child_of(j);
                    } else {
                        end = m.child(sign, p, ith + 1, n);
                    }
                    check_resize(p_tgt + end - beg, tgt);
                    tgt.copy_bits(p_tgt, m.bv, beg, end - beg);
                    p_tgt += end - beg;
                    sol |= (1 << (i + 1));
                } else if (shared & (1 << (2 * i + 1))) {
                    //A''[i] = A'[i]
                    check_resize(p_tgt + sol1[i].size(), tgt);
                    tgt.copy_bits(p_tgt, sol1[i].bv, 0, sol1[i].size());
                    p_tgt += sol1[i].size();
                    sol |= (1 << (i + 1));
                }
            }

            //A''[3] is not empty => copy A''[3]
            if (!sol2[3].empty()) {
                check_resize(p_tgt + sol2[3].size(), tgt);
                tgt.copy_bits(p_tgt, sol2[3].bv, 0, sol2[3].size());
                sol |= 16;
            }
            if (!sol) return 0; //If the tree is empty, we return false
            sdsl::bits::write_int(tgt.data(), sol, gap - 5, 5);
            return last;
        }


        static bool combine3(bitmap &part_1, bitmap &part_2, bitmap &tgt) {
            if (part_1.empty() && part_2.empty()) return false;

            if (part_2.empty()) {
                tgt = std::move(part_1);
            } else if (part_1.empty()) {
                tgt = std::move(part_2);
            } else {
                check_resize(part_1.size() + part_2.size(), tgt);
                uint64_t p_1 = 0, p_2 = 0, p_tgt = 0;
                rec_merge(tgt, p_tgt, part_1, p_1, part_2, p_2);
                //p_tgt += part_1.size() + part_2.size();
                tgt.resize(p_tgt);
            }
            return true;
        }

        template<class Matrix>
        static bool rec_mult3(bitmap &tgt, uint64_t gap, const Matrix &a, uint64_t &p_a, const Matrix &b,
                              uint64_t &p_b) {
            uint8_t sign_a, sign_b, sign, mask;
            sign_a = read_louds(a.bv, p_a);
            sign_b = read_louds(b.bv, p_b);
#if VERBOSE
            std::cout << "In A: Position= " <<  p_a << " Sign=" << (uint64_t) sign_a << std::endl;
            std::cout << "In B: Position= " <<  p_b << " Sign=" << (uint64_t) sign_b << std::endl;
#endif

            if (sign_a & 0x1) {
                sign = (((get_value(sign_a, 0) & get_value(sign_b, 0)) | (get_value(sign_a, 1) & get_value(sign_b, 2)))
                        << 1) +
                       (((get_value(sign_a, 0) & get_value(sign_b, 1)) | (get_value(sign_a, 1) & get_value(sign_b, 3)))
                        << 2) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 0)) | (get_value(sign_a, 3) & get_value(sign_b, 2)))
                        << 3) +
                       (((get_value(sign_a, 2) & get_value(sign_b, 1)) | (get_value(sign_a, 3) & get_value(sign_b, 3)))
                        << 4);
                if (sign > 0) {
                    ++sign; //add the 1bit of the last interanal node
                    tgt.from_sign(sign);
#if VERBOSE
                    std::cout << "Sign in last internal node: " << (uint64_t) sign << std::endl;
#endif
                    return true;
                }
#if VERBOSE
                std::cout << "No solution in last internal node" << std::endl;
#endif
                return false;
            }


            uint8_t sol[4];
            bitmap part[4];
            uint64_t p_tgt = gap; //reserve the first 5 bits for the signature of the root

            uint64_t c_a[4], c_b[4];
            uint64_t n_a = a.children(sign_a);
            uint64_t n_b = b.children(sign_b);

            uint8_t t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                c_a[i - 1] = 0;
                if (sign_a & (0x1 << i)) {
                    if (sign_b & mult_col[i - 1]) {
                        c_a[i - 1] = a.child(sign_a, p_a, t, n_a);
                    }
                    ++t;
                } else {
                    c_a[i - 1] = 0;
                }
            }
            t = 1;
            for (uint8_t i = 1; i <= 4; ++i) {
                if (sign_b & (0x1 << i)) {
                    if (sign_a & mult_row[i - 1]) {
                        c_b[i - 1] = b.child(sign_b, p_b, t, n_b);
                    }
                    ++t;
                } else {
                    c_b[i - 1] = 0;
                }
            }

            //A0 * B0 + A1 * B2
#if VERBOSE
            std::cout << "A0 * B0 + A1 * B2" << std::endl;
#endif
            //{
            bitmap part_1, part_2;
            prepare3(c_a[0], c_b[0], c_a[1], c_b[2], part_1, part_2, a, b);
            //prepare_old(0, 0, 1, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[0] = combine3(part_1, part_2, part[0]);
            //}

            //A0 * B1 + A1 * B3
#if VERBOSE
            std::cout << "A0 * B1 + A1 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.clear();
            part_2.clear();
            prepare3(c_a[0], c_b[1], c_a[1], c_b[3], part_1, part_2, a, b);
            //prepare_old(0, 1, 1, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[1] = combine3(part_1, part_2, part[1]);
            //}

            //A2 * B0 + A3 * B2
#if VERBOSE
            std::cout << "A2 * B0 + A3 * B2" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.clear();
            part_2.clear();
            prepare3(c_a[2], c_b[0], c_a[3], c_b[2], part_1, part_2, a, b);
            //prepare_old(2, 0, 3, 2, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[2] = combine3(part_1, part_2, part[2]);
            //}
            //A2 * B1 + A3 * B3
#if VERBOSE
            std::cout << "A2 * B1 + A3 * B3" << std::endl;
#endif
            //{
            //    bitmap part_1, part_2;
            part_1.clear();
            part_2.clear();
            prepare3(c_a[2], c_b[1], c_a[3], c_b[3], part_1, part_2, a, b);
            //prepare_old(2, 1, 3, 3, sign_a, sign_b, part_1, part_2, a, p_a, b, p_b, aux);
#if VERBOSE
                std::cout << "Part 1: " << part_1.size() << std::endl;
                std::cout << "Part 2: " << part_2.size() << std::endl;
#endif
            sol[3] = combine3(part_1, part_2, part[3]);
            //}

            sign = (sol[0] << 1) + (sol[1] << 2) + (sol[2] << 3) + (sol[3] << 4);
            if (!sign) return false; //If the tree is empty, we return false

            uint64_t bits_copy = 5 + part[0].size() + part[1].size() + part[2].size() + part[3].size();
            tgt.resize(tgt.size() + bits_copy);
            sdsl::bits::write_int(tgt.data(), sign, gap - 5, 5);
            uint64_t p = gap;
            for (uint8_t i = 0; i < 4; ++i) {
                if (sol[i]) {
                    tgt.copy_bits(p, part[i], 0, part[i].size());
                    p += part[i].size();
                }
            }
            return true;
        }

    public:
        template<class Matrix>
        static void sum(Matrix &r, Matrix &a, Matrix &b) {
            auto bv = bitmap(a.bv.size() + b.bv.size());
            sdsl::bits::write_int(bv.data(), 6, 0, 5);
            uint64_t i = 5, j = 5, k = 5;
            //rec_msum(bv, k, a, i, b, j);
            rec_merge(bv, k, a.bv, i, b.bv, j);
            bv.resize(k);
            r = Matrix(bv, a.dimensions, a.b);
        }

        //TODO: const k2_tree<> parameters
        static void mult(k2_tree<> &r, k2_tree<> &a, k2_tree<> &b) {
            bitmap bv(5);
            sdsl::bits::write_int(bv.data(), 6, 0, 5);
            uint64_t i = 5, j = 5, k = 5;
            bool ne = rec_mult(bv, 10, a, i, b, j);
            if (!ne) bv.resize(5);
            r = k2_tree<>(bv, a.dimensions, a.b);
        }

        template<class Matrix>
        static void mult5(Matrix &r, Matrix &a, Matrix &b) {
            bitmap bv(5);
            sdsl::bits::write_int(bv.data(), 6, 0, 5);
            uint64_t i = 5, j = 5, k = 5;
            rec_mult5(bv, 10, a, i, b, j);
            r = Matrix(bv, a.dimensions, a.b);
        }


        template<class Matrix>
        static void op_and(Matrix &r, Matrix &a, Matrix &b) {
            auto bv = bitmap(std::min(a.bv.size(), b.bv.size()));
            sdsl::bits::write_int(bv.data(), 6, 0, 5);
            uint64_t i = 5, j = 5, k = 5;
            rec_and_opt(bv, k, a, i, b, j);
            bv.resize(k);
            r = Matrix(bv, a.dimensions, a.b);
        }

        template<class Matrix>
        static void clos(Matrix &r, Matrix &a, bool pos) {
            bitmap bv(5);
            sdsl::bits::write_int(bv.data(), 6, 0, 5);
            uint64_t i = 5;
            rec_clos_opt(bv, 10, a, i);
            if (pos) {
                r = Matrix(bv, a.dimensions, a.b);
            }else {
                std::cout << "*: Not implemented yet" << std::endl;
                exit(0);
            }
        }

        template<class Matrix>
        static void mult_vec(std::vector<double> &r, Matrix &a, std::vector<double> &b) {
            r = std::vector<double>(a.dimensions, 0.0);
            if (a.get_elems() == 0) return;
            uint64_t i = 5, side = (1ULL << a.height);
            rec_mult_vec(r, a, i, b, side, 0, 0);
        }

        //TODO: const k2_tree<> parameters
        static void mult2(k2_tree<> &r, k2_tree<> &a, k2_tree<> &b) {
            partition tgt;
            tgt.bv.resize(5);
            tgt.nodes.push_back(0); //mock
            sdsl::bits::write_int(tgt.bv.data(), 6, 0, 5);
            uint64_t i = 5, j = 5, k = 5;
            bool ne = rec_mult2(tgt, 10, a, i, b, j);
            if (!ne) tgt.bv.resize(5);
            r = k2_tree<>(tgt.bv, a.dimensions, a.b);
        }

        static void mult3(k2_tree<> &r, k2_tree<> &a, k2_tree<> &b) {
            bitmap bv(5);
            sdsl::bits::write_int(bv.data(), 6, 0, 5);
            uint64_t i = 5, j = 5, k = 5;
            bool ne = rec_mult3(bv, 10, a, i, b, j);
            if (!ne) bv.resize(5);
            r = k2_tree<>(bv, a.dimensions, a.b);
        }

        static void mult4(k2_tree<> &r, k2_tree<> &a, k2_tree<> &b) {
            partition tgt;
            tgt.bv.resize(5);
            tgt.nodes.push_back(0); //mock
            sdsl::bits::write_int(tgt.bv.data(), 6, 0, 5);
            uint64_t i = 5, j = 5, k = 5;
            bool ne = rec_mult4(tgt, 10, a, i, b, j, 0, 5);
            if (!ne) tgt.bv.resize(5);
            r = k2_tree<>(tgt.bv, a.dimensions, a.b);
        }
    };
}

#endif //K2_TREE_OPERATIONS_HPP
