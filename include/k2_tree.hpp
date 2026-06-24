/***
BSD 2-Clause License

Copyright (c) 2018, Adrián
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

* Redistributions of source code must retain the above copyright notice, this
  list of conditions and the following disclaimer.

* Redistributions in binary form must reproduce the above copyright notice,
  this list of conditions and the following disclaimer in the documentation
  and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
**/


//
// Created by Adrián on 29/03/2020.
//

#ifndef K2_TREE_HPP
#define K2_TREE_HPP

#define BITMAP_RESIZE 512
#define ARRAY_RESIZE 64

#include <sdsl/bit_vectors.hpp>
#include <algorithm>
#include <zeta_order.hpp>
#include <result.hpp>
#include <util.hpp>
#include <stack>
//#include <rmM_tree_lite.hpp>
#include <rmM_tree_lite_co.hpp>
#include <pioneers.hpp>


namespace cds {

//   template <class fwd_support_t = rmM_tree_lite>
    template <class fwd_support_t = rmM_tree_lite_co>
    class k2_tree {
    public:

        typedef int64_t value_type;
        typedef uint64_t size_type;
        typedef  std::vector<std::vector<int64_t>> input_type;
        typedef fwd_support_t fwd_support_type;

        const static size_type node_length = 5;
        const static size_type k = 2;
        const static size_type k2 = 4;

    private:

        size_type m_dimensions;
        size_type m_height;
        bitmap m_bv;
        size_type m_b;
        fwd_support_type m_fwd_support;

        void copy(const k2_tree &p){
            std::cout << "copy" << std::endl;
            m_height = p.m_height;
            m_dimensions = p.m_dimensions;
            m_bv = p.m_bv;
            m_b = p.m_b;
            m_fwd_support = p.m_fwd_support;
        }


        template <class Container>
        inline void check_resize(Container&& cont, const size_type pos) {
            if(pos >= cont.size()){
                cont.resize(cont.size()*2);
            }
        }


        void init_construction(size_type dim){
            m_dimensions = dim;
            m_height = (size_type) std::ceil(std::log(m_dimensions)/std::log(k));
        }

        void init_construction( input_type &adjacency_lists){
            m_dimensions = adjacency_lists.size();
            m_height = (size_type) std::ceil(std::log(m_dimensions)/std::log(k));
        }

        void to_zorder(input_type &adjacency_lists, std::vector<size_type> &edges_z_order) {
            //1. Edges z-order
            for(size_type r = 0; r < adjacency_lists.size(); ++r){
                for(size_type c : adjacency_lists[r]){
                    edges_z_order.push_back(codes::zeta_order::encode(c, r));
                }
            }
            //2. Sort edges z-order
            std::sort(edges_z_order.begin(), edges_z_order.end());
        }


        void to_zorder(std::vector<uint32_t> &coords, std::vector<size_type> &edges_z_order) {
            //1. Edges z-order
            for(size_type i = 0; i < coords.size(); i += 2){
                edges_z_order.push_back(codes::zeta_order::encode(coords[i+1], coords[i]));
            }
            //2. Sort edges z-order
            std::sort(edges_z_order.begin(), edges_z_order.end());
        }

        void init_structure(){
            m_bv = bitmap(BITMAP_RESIZE);
        }

        void construction(const std::vector<size_type> &edges_z_order, const size_type b){


            typedef std::tuple<size_type , size_type, size_type,size_type> t_part_tuple;


            //4. Init bitmap
            m_bv[0] = 0;
            m_bv[1] = 1;
            m_bv[2] = 1;
            m_bv[3] = 0;
            m_bv[4] = 0;

            size_type bsize = 1ULL << m_height;
            std::stack<t_part_tuple> q;
            q.push(t_part_tuple(0, edges_z_order.size()-1, bsize/k , 0));

            size_type i, j, z_0;
            size_type t = k2+1;

            //5. Split the top of q into its children
            while (!q.empty()) {
                std::tie(i, j, bsize, z_0) = q.top();
                q.pop();
                check_resize(m_bv, t+4);
                m_bv[t] = (bsize==1);
                auto elements = bsize * bsize;
                for(size_type z_child = k2; z_child > 0; --z_child){
                    auto le = util::search::lower_or_equal_search(i, j, edges_z_order, z_0 + z_child*elements-1);
                    if(le != -1ULL && edges_z_order[le] >= z_0 + (z_child-1)*elements){
                        m_bv[t+z_child] = 1;
                        if(bsize>1) q.push(t_part_tuple(i, le, bsize/k, z_0 + (z_child-1)*elements));
                    }else{
                        m_bv[t+z_child] = 0;
                    }
                }
                t+=5;
            }
            m_bv.resize(t);
            m_b = b;
            m_fwd_support = fwd_support_type(&m_bv, b);
            //print();

        }


    public:

        const size_type &height = m_height;
        const size_type &dimensions = m_dimensions;
        const bitmap &bv = m_bv;
        const size_type &b = m_b;

        k2_tree() = default;

        //Pre: adjacency_lists have to contain at least one element
        k2_tree(input_type &adjacency_lists, const size_type b) {
            init_structure();
            init_construction(adjacency_lists);
            std::vector<size_type> edges_z_order;
            to_zorder(adjacency_lists, edges_z_order);
            construction(edges_z_order, b);
        }

        //Pre: adjacency_lists have to contain at least one element
        k2_tree(std::vector<uint32_t> &coords, const size_type dim, const size_type b) {
            size_type h, total_size;
            init_structure();
            init_construction(dim);
            std::vector<size_type> edges_z_order;
            to_zorder(coords, edges_z_order);
            construction(edges_z_order, b);
        }

        k2_tree(bitmap &bv, const size_type dimensions, const size_type b){
            m_dimensions = dimensions;
            m_height = (size_type) std::ceil(std::log(m_dimensions)/std::log(k));
            m_bv = std::move(bv);
            m_b = b;
            m_fwd_support = fwd_support_type(&m_bv, b);
        }

        //! Copy constructor
        k2_tree(const k2_tree &p) {
            copy(p);
        }

        //! Move constructor
        k2_tree(k2_tree &&p) {
            *this = std::move(p);
        }

        //! Assignment move operation
        k2_tree &operator=(k2_tree &&p) {
            if (this != &p) {
                m_height = p.m_height;
                m_dimensions = p.m_dimensions;
                m_bv = std::move(p.m_bv);
                m_b = p.m_b;
                m_fwd_support = std::move(p.m_fwd_support);
                m_fwd_support.set_vector(&m_bv);
            }
            return *this;
        }

        //! Assignment operator
        k2_tree &operator=(const k2_tree &p) {
            if (this != &p) {
                copy(p);
            }
            return *this;
        }

        //! Swap method
        /*! Swaps the content of the two data structure.
        *  You have to use set_vector to adjust the supported bit_vector.
        *  \param bp_support Object which is swapped.
        */
        void swap(k2_tree &p) {
            std::swap(m_dimensions, p.m_dimensions);
            std::swap(m_height, p.m_height);
            std::swap(m_bv, p.m_bv);
            std::swap(m_b, p.m_b);
            sdsl::util::swap_support(m_fwd_support, p.m_fwd_support, &m_bv, &p.m_bv);
        }

        size_type root() {
            return 5;
        }

        inline uint8_t read_louds(size_type v) {
            return sdsl::bits::read_int(m_bv.data() + (v >> 6), v & 0x3F, node_length);
        }

        inline bool is_last_internal(uint8_t louds) {
            return (louds & 0x1);
        }

         inline size_type children(uint8_t louds) const {
            //if(is_last_internal(louds)) return 4;
            //return sdsl::bits::cnt(louds) - is_last_internal(louds);
            return util::louds::children(louds);
        }


         bool is_leaf(size_type v) {
            return (v % 5);
        }

        size_type child(uint8_t louds, size_type v, uint8_t t, uint8_t c) const {
            if(is_last_internal(louds)) return v + sdsl::bits::sel(louds, t+1);
            if(t == 1) return v + node_length;
            return m_fwd_support.fwdsearch(v, -1, c-(t-1)) + node_length;
        }

        size_type childInternal(uint8_t louds, size_type v, uint8_t t, uint8_t c) const {
            //if(is_last_internal(louds)) return v + sdsl::bits::sel(louds, t+1);
            if(t == 1) return v + node_length;
            return m_fwd_support.fwdsearch(v, -1, c-(t-1)) + node_length;
        }

        /*size_type parent(size_type v) {
            if(is_leaf(v)) return v/node_length * node_length;
            return m_fwd_support.bwdsearch(v-node_length, 0, true);
        }*/

        std::pair<size_type, size_type> range_leaves(uint8_t louds, size_type v) const  {
            if (is_last_internal(louds)) return {v, v+node_length-1};
            //delta=0 to consider all the open parenthesis
            auto l = m_fwd_support.fwdsearch(v, -1, 0);
            return {v, l+node_length-1};
        }

        void print() {
            std::cout << "[pos=0] ";
            for(size_type i = 0; i < m_bv.size(); ++i){
                std::cout << m_bv[i];
                if((i+1) % 5 == 0) std::cout << " | [pos=" << i+1 << "] ";
            }
            std::cout << std::endl;
        }

        void rec_get_points(std::vector<std::pair<uint32_t, uint32_t>> &r, uint64_t v, uint64_t side_size,
                            uint32_t row, uint32_t col) {

            auto sign = read_louds(v);
            if(sign & 0x1) {
                for (uint i = 0; i < 4; ++i) {
                    if (sign & (1 << (i+1))) {
                        r.emplace_back(row + (i/2), col + (i % 2));
                    }
                }
                //r.emplace_back(col, row);
            }else {
                uint8_t t = 1;
                uint8_t c = children(sign);
                for(uint8_t i = 0; i < 4; ++i) {
                    if(sign & (1 << (i+1))){
                        auto v_i = child(sign, v, t, c);
                        auto x_i = row + (i / 2) * side_size;
                        auto y_i = col + (i % 2) * side_size;
                        rec_get_points(r, v_i, side_size/2, x_i, y_i);
                        ++t;
                    }
                }
            }

        }


        inline static bool get_value_at_pos(uint8_t sign, uint8_t i) {
            return (sign >> (i+1)) & 0x1;
        }


        /*improved version --> see rec_range_buf_avoid_possible_child_calls()
         */
        void rec_range(std::vector<std::pair<uint32_t, uint32_t>> &r, uint64_t v, uint64_t n,
                           uint32_t p1, uint32_t p2,
                           uint32_t q1, uint32_t q2,
                           uint32_t dp, uint32_t dq) {

            auto sign = read_louds(v);
            uint32_t n_k = n / k;
            if(sign & 0x1) { //TODO revisar
                for (uint32_t i = p1; i <= p2; ++i ) {
                    for (uint32_t j = q1; j <= q2; ++j ) {
                        auto bit = i * k + j;
                        if (get_value_at_pos(sign,bit)) {       //** FARI, debería ser así ¿non?
                        //if ( sign & (1 << bit) ) {              //** FARI, isto está ben ??
                            r.emplace_back(dp + i, dq + j);
                            //r.push_back({dp + i, dq + j});

                        }
                    }
                }
            }else {
                uint8_t c = children(sign);
                uint32_t np1,np2,nq1,nq2;
                for (uint32_t i = p1 / n_k; i <= p2 / n_k; ++i ) {
                    if (i == p1 / n_k) np1 = p1 % n_k;
                    else np1 = 0;
                    if (i == p2 / n_k) np2 = p2 % n_k;
                    else np2 = n_k -1;
                    for (uint32_t j = q1 / n_k; j <= q2 / n_k; ++j) {
                        if (j == q1 / n_k) nq1 = q1 % n_k;
                        else nq1 = 0;
                        if (j == q2 / n_k) nq2 = q2 % n_k;
                        else nq2 = n_k -1;

                        // DEVOLVÍA RESULTADOS DE MÁIS. NON CONTINUAR SE O bit correspondente da sinatura é 0  ??
                        //
                        auto bit = i * k + j;    //** FARI: evita chamadas innecesarias se xa sabemos que non hai un 1 no cuadrante da bit-th submatriz
                        if (get_value_at_pos(sign,bit)) {
                            uint64_t v_i =  child(sign, v, util::louds::get_ith(sign, i*k + j), c);
                            rec_range(r, v_i, n_k, np1, np2, nq1, nq2, dp + n_k * i, dq + n_k * j);
                        }

                    }
                }
            }
        }

        // recovers all the cells in [r1..r2] x [c1..c2]
        // writes 2n integers in buffer, which must be preallocated
        // to 2*elems of uint64_t (worst case)
        // returns number of elements found. just counts if buffer is NULL
        /* Now range_query_buf() calls the improved version:
         *  rec_range_buf_avoid_possible_child_calls()  instead of this rec_range_buf() */
        void rec_range_buf(uint64_t *r, uint64_t * count, uint64_t v, uint64_t n,
                           uint32_t p1, uint32_t p2, uint32_t q1, uint32_t q2,
                           uint32_t dp, uint32_t dq) {

            auto sign = read_louds(v);
            uint32_t n_k = n / k;
            if(sign & 0x1) { //TODO revisar
                for (uint32_t i = p1; i <= p2; ++i ) {
                    for (uint32_t j = q1; j <= q2; ++j ) {
                        auto bit = i * k + j;
                        if (get_value_at_pos(sign,bit)) {       //** FARI, debería ser así ¿non?
                        //if ( sign & (1 << bit) ) {              //** FARI, isto está ben ??
                            //r.emplace_back(dp + i, dq + j);
                            uint64_t pos = *count;
                            r[pos]=dp+i;
                            r[pos+1]=dq+j;
                            *count +=2;
                        }
                    }
                }
            }else {
                uint8_t c = children(sign);
                uint32_t np1,np2,nq1,nq2;
                for (uint32_t i = p1 / n_k; i <= p2 / n_k; ++i ) {
                    if (i == p1 / n_k) np1 = p1 % n_k;
                    else np1 = 0;
                    if (i == p2 / n_k) np2 = p2 % n_k;
                    else np2 = n_k -1;
                    for (uint32_t j = q1 / n_k; j <= q2 / n_k; ++j) {
                        if (j == q1 / n_k) nq1 = q1 % n_k;
                        else nq1 = 0;
                        if (j == q2 / n_k) nq2 = q2 % n_k;
                        else nq2 = n_k -1;

                        auto bit = i * k + j;    //** FARI: evita chamadas innecesarias se xa sabemos que non hai un 1 no cuadrante da bit-th submatriz
                        if (get_value_at_pos(sign,bit)) {
                            uint64_t v_i;
                            //if (bit==0)
                            //    v_i =  v + node_length;
                            //else
                            v_i =  childInternal(sign, v, util::louds::get_ith(sign, i*k + j), c);

                            rec_range_buf(r, count,v_i, n_k, np1, np2, nq1, nq2, dp + n_k * i, dq + n_k * j);
                        }
                    }
                }
            }
        }


    // recovers all the cells in [r1..r2] x [c1..c2]
        // writes 2n integers in buffer, which must be preallocated
        // to 2*elems of uint64_t (worst case)
        // returns number of elements found. just counts if buffer is NULL
        /* call range_query_buf (below) instead of this */
        uint64_t rec_range_buf_avoid_possible_child_calls(uint64_t *r, uint64_t * count, uint64_t v, uint64_t n,
                           uint32_t p1, uint32_t p2, uint32_t q1, uint32_t q2,
                           uint32_t dp, uint32_t dq) {

            auto sign = read_louds(v);
            uint32_t n_k = n / k;
            if(sign & 0x1) { //TODO revisar
                for (uint32_t i = p1; i <= p2; ++i ) {
                    for (uint32_t j = q1; j <= q2; ++j ) {
                        auto bit = i * k + j;
                        if (get_value_at_pos(sign,bit)) {       //** FARI, debería ser así ¿non?
                        //if ( sign & (1 << bit) ) {              //** FARI, isto está ben ??
                            //r.emplace_back(dp + i, dq + j);
                            uint64_t pos = *count;
                            r[pos]=dp+i;
                            r[pos+1]=dq+j;
                            *count +=2;
                        }
                    }
                }
                return v;
            }else {
                uint8_t c = children(sign);
                uint32_t np1,np2,nq1,nq2;
                uint64_t vp = 0, tp = 0, t;
                bool last_child = false;
                for (uint32_t i = p1 / n_k; i <= p2 / n_k; ++i ) {
                    if (i == p1 / n_k) np1 = p1 % n_k;
                    else np1 = 0;
                    if (i == p2 / n_k) np2 = p2 % n_k;
                    else np2 = n_k -1;
                    for (uint32_t j = q1 / n_k; j <= q2 / n_k; ++j) {
                        if (j == q1 / n_k) nq1 = q1 % n_k;
                        else nq1 = 0;
                        if (j == q2 / n_k) nq2 = q2 % n_k;
                        else nq2 = n_k -1;

                        auto bit = i * k + j;    //** FARI: evita chamadas innecesarias se xa sabemos que non hai un 1 no cuadrante da bit-th submatriz
                        if (get_value_at_pos(sign,bit)) {
                            uint64_t v_i;
                            t = util::louds::get_ith(sign, bit);
                            last_child = (t == c);
                            if (vp && tp == t-1) v_i = vp + 5;
                            else v_i =  childInternal(sign, v, t, c);
                            vp = rec_range_buf_avoid_possible_child_calls(r, count,v_i, n_k, np1, np2, nq1, nq2, dp + n_k * i, dq + n_k * j);
                            tp = t;
                        }
                    }
                }
                /////
                if (last_child) return vp;
                return 0;
            }
        }


        /* this is the range query equivalent to that in k2-tree-rpq baseline*/
        void range_query_buf(uint64_t *r, uint64_t * count, uint64_t v, uint64_t n,
                       uint32_t p1, uint32_t p2, uint32_t q1, uint32_t q2,
                       uint32_t dp, uint32_t dq) {
            //rec_range_buf(r, count, v, n, p1, p2, q1, q2, dp, dq);
            rec_range_buf_avoid_possible_child_calls(r, count, v, n, p1, p2, q1, q2, dp, dq);
            *count /= 2;  // because count was the number of elems in buffer r;
        }

        std::vector<std::pair<uint32_t, uint32_t>> get_points() {
            std::vector<std::pair<uint32_t, uint32_t>> r;
            if(m_bv.size() == 5) return r;
            rec_get_points(r, 5, 1 << (height-1), 0, 0);
            std::cout << "Size: " << r.size() << std::endl;
            return r;

        }

        //! Serializes the data structure into the given ostream
        size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, const std::string name="")const
        {
            sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(
                    v, name, sdsl::util::class_name(*this));
            size_type written_bytes = 0;
            written_bytes += sdsl::write_member(m_height, out, child, "height");
            written_bytes += sdsl::write_member(m_dimensions, out, child, "dimensions");
            written_bytes += sdsl::write_member(m_b, out, child, "b");
            written_bytes += m_bv.serialize(out, child, "bv");
            written_bytes += m_fwd_support.serialize(out, child, "fwd_support");
            return written_bytes;
        }

        //! Loads the data structure from the given istream.
        void load(std::istream& in)
        {
            sdsl::read_member(m_height, in);
            sdsl::read_member(m_dimensions, in);
            sdsl::read_member(m_b, in);
            m_bv.load(in);
            m_fwd_support.load(in, &m_bv);
        }

        inline uint64_t get_elems() {
            return m_fwd_support.get_elems();
        }

    };

    typedef k2_tree<pioneers<>> k2_tree_pioneers_type;
    typedef k2_tree<pioneers<sdsl::sd_vector<>>> k2_tree_pioneers_sd_type;
}


#endif //INC_2D_BLOCK_TREE_K2_TREE_HPP
