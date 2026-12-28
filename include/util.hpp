// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2018-2026 Adrián Gómez Brandón and contributors

//
// Created by Adrián on 09/09/2019.
//

#ifndef UTIL_HPP
#define UTIL_HPP

#include <stdint.h>

namespace util {

    namespace louds {

        static const uint8_t child[60] = {
                1, 0, 0, 0, //1000
                0, 1, 0, 0, //0100
                1, 2, 0, 0, //1100
                0, 0, 1, 0, //0010
                1, 0, 2, 0, //1010
                0, 1, 2, 0, //0110
                1, 2, 3, 0, //1110
                0, 0, 0, 1, //0001
                1, 0, 0, 2, //1001
                0, 1 ,0, 2, //0101
                1, 2, 0, 3, //1101
                0, 0, 1, 2, //0011
                1, 0, 2, 3, //1011
                0, 1, 2, 3, //0111
                1, 2, 3, 4 //1111
        };

        static uint8_t get_ith(uint8_t sign, uint8_t i) {
            return child[4*((sign>>1) - 1) + i];
        }

        static uint64_t children(uint8_t sign) {
            return sdsl::bits::cnt(sign) - (sign & 0x1);
        }

    }

    namespace search {

        /**
         * If v exists, returns its last position
         * If v not exists, returns the position of the max value which is lower than v
         */
        template <class Container, class Value>
        uint64_t lower_or_equal_search(const uint64_t i, const uint64_t j, const Container& cont, const Value &v){
            if(i > j) return -1;
            auto l = i - 1;
            auto r = j + 1;
            while(l + 1 < r){
                auto mid = (r - l) / 2 + l;
                if(cont[mid] < v){
                    l = mid;
                }else if (cont[mid] > v){
                    r = mid;
                }else{
                    l = mid;
                }
            }
            return l;
        }


    }
}

#endif //INC_2D_BLOCK_TREE_SEARCH_UTIL_HPP
