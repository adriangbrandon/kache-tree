//
// Created by adrian on 17/4/25.
//

#ifndef RMM_TREE_LITE_HPP
#define RMM_TREE_LITE_HPP

#include <cstdint>
#include <rmM_tree_algorithm_lite.hpp>
#include <tables.hpp>

namespace cds {

    class rmM_tree_lite {
    public:
        typedef uint64_t size_type;
        typedef uint64_t value_type;
        //TODO: update the int32_t to int8_t (in a kd-tree it is enough to store the excess and minimum excess)
        typedef struct {
            int32_t e;
            int32_t m;
        } info_type;

    private:
        const bitmap* m_ptr_bv_louds = nullptr;
        std::vector<info_type> m_tree;
        size_type m_n; //number of LOUDS nodes
        size_type m_b; //size of block in number of LOUDS nodes
        size_type m_r; //r leaves and r-1 internal nodes of the rmM-tree
        size_type m_h; //height of the rmM-tree

        size_type m_elems; //number of ones in the leaves.


        //Given a leaf number k [0..r-1], computes the position of the leaf in the rmM-tree
        inline size_type leafnum(size_type k) const{
            if (k < 2*m_r - (1ULL << m_h)) {
                return (1ULL << m_h) - 1 + k;
            }
            return (1ULL << m_h) - 1 - m_r + k;
        }

        //Given a position of a leaf in the rmM-tree, computes the left-to-right position of leaf i [0..r-1]
        inline size_type numleaf(size_type i) const{
            if (i >= (1ULL << m_h)-1) {
                return i - ((1ULL << m_h)-1);
            }
            return (i+m_r) - ((1ULL << m_h)-1);
        }

        inline static size_type parent(size_type i) {
            return (i-1)/2;
        }

        inline static bool is_left_child(size_type i) {
            return i&0x1;
        }

        inline static bool is_right_child(size_type i) {
            return !(i&0x1);
        }

        inline bool is_leaf(size_type i) const {
            return (i >= m_r-1);
        }

        inline static size_type left_child(size_type i) {
            return 2*i+1;
        }

        inline static size_type right_child(size_type i) {
            return 2*i+2;
        }

        inline static size_type depth(size_type i) {
            return sdsl::bits::hi(i+1)+1;
        }

        //leftmost position of the next depth
        inline static size_type lmnd(size_type d) {
            return (1ULL << d) - 1;
        }

        void update_leaf(uint16_t louds, size_type i, size_type d) {
            if(d == 0) {
                m_tree[i].e = excess_lite::data.table[louds].e;
                m_tree[i].m = excess_lite::data.table[louds].m;
                m_elems += excess_lite::data.table[louds].elems;
            }else {
                m_tree[i].m = std::min(m_tree[i].m, m_tree[i].e + excess_lite::data.table[louds].m);
                m_tree[i].e = m_tree[i].e + excess_lite::data.table[louds].e;
                m_elems += excess_lite::data.table[louds].elems;
            }
        }

        void update_internal(size_type i) {
            size_type l = left_child(i), r= right_child(i);
            m_tree[i].e = m_tree[l].e + m_tree[r].e;
            m_tree[i].m = std::min( m_tree[l].m, m_tree[l].e + m_tree[r].m);
        }

        void build(const bitmap* bv_louds, size_type b) {
            if (bv_louds->empty()) return;
            //1. Init varaibles
            m_ptr_bv_louds = bv_louds;
            m_b = b;
            m_n = m_ptr_bv_louds->size()/excess_lite::node_length;
            m_r = (m_n + m_b - 1) / m_b; //ceil of n/b
            m_h =  std::ceil(std::log2(m_r));
            m_elems = 0;

            //2. Allocate the tree
            m_tree.resize(2*m_r);
            m_tree[2*m_r-1].m = INT32_MAX;
            //3. Building the leaves
            size_type i;
            uint16_t louds;
            uint8_t off = 0;
            const uint64_t* word = m_ptr_bv_louds->data();

            size_type p = 0, beg, end;
            for(size_type k = 0; k < m_r; ++k) {
                i = leafnum(k);
                beg = p;
                end =  std::min(beg + m_b * excess_lite::node_length, m_ptr_bv_louds->size());
                while(p + excess_lite::chunk_length < end) {
                    louds = sdsl::bits::read_int_and_move(word, off, excess_lite::chunk_length);
                    update_leaf(louds, i, p-beg);
                    p += excess_lite::chunk_length;
                }
                if(p < end) {
                    if(k == m_r-1) {
                        louds = sdsl::bits::read_int(word, off, end - p);
                    }else {
                        louds = sdsl::bits::read_int_and_move(word, off, end - p);
                    }
                    update_leaf(louds, i, p-beg);
                    p = end;
                }
            }
            /*for(size_type k = 0; k < m_r; ++k) {
                i = leafnum(k);
                size_type d = 0;
                while(d + excess_lite::chunk_length < m_b * excess_lite::node_length) {
                    louds = sdsl::bits::read_int_and_move(word, off, excess_lite::chunk_length);
                    update_leaf(louds, i, d);
                    d += excess_lite::chunk_length;
                }
                if(d < m_b * excess_lite::node_length) {
                    if(k == m_r-1) {
                        louds = sdsl::bits::read_int(word, off, m_b * excess_lite::node_length - d);
                    }else {
                        louds = sdsl::bits::read_int_and_move(word, off, m_b * excess_lite::node_length - d);
                    }
                    update_leaf(louds, i, d);
                }
            }*/

            //4. Building internal nodes
            for(int64_t j = m_r-2; j >= 0; --j) {
                update_internal(j);
            }

        }

        void copy(const rmM_tree_lite& other) {
            m_ptr_bv_louds = other.m_ptr_bv_louds;
            m_tree = other.m_tree;
            m_n = other.m_n;
            m_b = other.m_b;
            m_r = other.m_r;
            m_h = other.m_h;
            m_elems = other.m_elems;
        }


    public:

        rmM_tree_lite() = default;

        rmM_tree_lite(const bitmap* bv_louds, size_type b) {
            build(bv_louds, b);
        }

        void rebuild(const bitmap* bv_louds, size_type b) {
            build(bv_louds, b);
        }

        rmM_tree_lite(const rmM_tree_lite& other) {
            copy(other);
        }

        rmM_tree_lite(rmM_tree_lite&& other) {
            *this = std::move(other);
        }

        rmM_tree_lite& operator=(const rmM_tree_lite& other) {
            if(this != &other) {
                copy(other);
            }
            return *this;
        }

        rmM_tree_lite& operator=(rmM_tree_lite&& other) {
            if(this != &other) {
                m_tree = std::move(other.m_tree);
                m_ptr_bv_louds = other.m_ptr_bv_louds;
                m_n = other.m_n;
                m_b = other.m_b;
                m_r = other.m_r;
                m_h = other.m_h;
                m_elems = other.m_elems;
            }
            return *this;
        }

        void swap(rmM_tree_lite& other) {
            std::swap(m_ptr_bv_louds, other.m_ptr_bv_louds);
            std::swap(m_tree, other.m_tree);
            std::swap(m_n, other.m_n);
            std::swap(m_b, other.m_b);
            std::swap(m_r, other.m_r);
            std::swap(m_h, other.m_h);
            std::swap(m_elems,other.m_elems);
        }

        void set_vector(const bitmap* bp) {
            m_ptr_bv_louds = bp;
        }

        void print() {
            size_type i = 0;
            for(auto &e : m_tree) {
                std::cout << "Node " << i << ": ";
                std::cout << e.e << " " << e.m << " " << std::endl;
                //std::cout << e.e << " " << e.m << " " << e.M << " " << e.n << std::endl;
                ++i;
            }
        }

        /**
         * @param i Position of the LOUDS signature in the bitvector
         * @param d Relative excess
         * @param delta Skips delta open parentheses in the DFUDS representation of the LOUDS signature
         * @return The position of the LOUDS signature in the bitvector with the excess d
         */
        size_type fwdsearch(size_type i, int64_t d, size_type delta = 1) const {
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = std::min((k+1) * m_b * excess_lite::node_length, m_ptr_bv_louds->size());
            auto r = fwdblock_delta(m_ptr_bv_louds, i, delta, d, limit);
            if(r.d == d) {
                return r.j;
            }
            auto v = leafnum(k); //position in the tree of the leaf
            auto l = depth(v);
            int64_t d_i = r.d;
            while(v + 1 < lmnd(l) && d_i + m_tree[v+1].m > d) {
                if (is_left_child(v)) {
                    d_i += m_tree[v+1].e;
                }
                v = parent(v);
                --l;
            }
            if (v+1 == lmnd(l)) return m_n*excess_lite::node_length;
            v = v + 1;
            while (!is_leaf(v)) { //v is an internal node
                if (d_i + m_tree[left_child(v)].m <= d) {
                    v = left_child(v);
                }else {
                    d_i += m_tree[left_child(v)].e;
                    v = right_child(v);
                }
            }
            k = numleaf(v);
            r = fwdblock_delta(m_ptr_bv_louds, k * m_b * excess_lite::node_length, 0, d - d_i,
                (k+1) * m_b * excess_lite::node_length);
            return r.j;
        }

        size_type fwdsearch20(size_type i, int64_t d, size_type delta = 1) const {
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = std::min((k+1) * m_b * excess_lite::node_length, m_ptr_bv_louds->size());
            auto r = fwdblock20_delta(m_ptr_bv_louds, i, delta, d, limit);
            if(r.d == d) {
                return r.j;
            }
            auto v = leafnum(k); //position in the tree of the leaf
            auto l = depth(v);
            int64_t d_i = r.d;
            while(v + 1 < lmnd(l) && d_i + m_tree[v+1].m > d) {
                if (is_left_child(v)) {
                    d_i += m_tree[v+1].e;
                }
                v = parent(v);
                --l;
            }
            if (v+1 == lmnd(l)) return m_n*excess_lite::node_length;
            v = v + 1;
            while (!is_leaf(v)) { //v is an internal node
                if (d_i + m_tree[left_child(v)].m <= d) {
                    v = left_child(v);
                }else {
                    d_i += m_tree[left_child(v)].e;
                    v = right_child(v);
                }
            }
            k = numleaf(v);
            r = fwdblock20_delta(m_ptr_bv_louds, k * m_b * excess_lite::node_length, 0, d - d_i,
                (k+1) * m_b * excess_lite::node_length);
            return r.j;
        }

        /**
         * @param i Position of the LOUDS signature in the bitvector
         * @param d Relative excess
         * @param mv_next Moves to the next bit in the DFUDS representation. In some cases, that means
         * moving to the next LOUDS signature
         * @return The position of the LOUDS signature in the bitvector with the excess d or the next one, if mv_next=true.
         */
        size_type bwdsearch(size_type i, int64_t d, bool mv_next = false) const {
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = k * m_b * excess_lite::node_length;
            auto r = bwdblock(m_ptr_bv_louds, i, d, limit, true);
            if(r.d == d) {
                if(mv_next && r.last_bit) return r.j + excess_lite::node_length;
                return r.j;
            }
            auto v = leafnum(k); //position in the tree of the leaf
            auto l = depth(v);
            int64_t d_i = r.d;
            while(v > lmnd(l-1) && d_i - m_tree[v-1].e + m_tree[v-1].m > d) {
                if (is_right_child(v)) {
                    d_i -= m_tree[v-1].e;
                }
                v = parent(v);
                --l;
            }
            if(v == lmnd(l-1)) return 0;
            v = v - 1;
            while (!is_leaf(v)) { //v is an internal node
                if (d_i - m_tree[right_child(v)].e + m_tree[right_child(v)].m <= d) {
                    v = right_child(v);
                }else {
                    d_i -= m_tree[right_child(v)].e;
                    v = left_child(v);
                }
            }
            k = numleaf(v);
            r = bwdblock(m_ptr_bv_louds, (k+1)*m_b*excess_lite::node_length, d - d_i,
                k*m_b * excess_lite::node_length);
            if(mv_next && r.last_bit) return r.j + excess_lite::node_length;
            return r.j;
        }

        size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, const std::string name="")const{
            sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(v, name, sdsl::util::class_name(*this));
            size_type written_bytes = 0;
            written_bytes += sdsl::write_member(m_n, out, child, "n");
            written_bytes += sdsl::write_member(m_b, out, child, "b");
            written_bytes += sdsl::write_member(m_r, out, child, "r");
            written_bytes += sdsl::write_member(m_h, out, child, "h");
            written_bytes += sdsl::write_member(m_elems, out, child, "h");
            written_bytes += sdsl::serialize_vector(m_tree, out, child, "tree");
            return written_bytes;
        }

        void load(std::istream& in, const bitmap* v=nullptr){
            sdsl::read_member(m_n, in);
            sdsl::read_member(m_b, in);
            sdsl::read_member(m_r, in);
            sdsl::read_member(m_h, in);
            sdsl::read_member(m_elems, in);
            m_tree.resize(2*m_r);
            sdsl::load_vector(m_tree, in);
            m_ptr_bv_louds = v;
        };

        //returns the number of points in the louds of the leaves of the tree
        size_type get_elems() {
            return m_elems;
        }


    };

}
#endif //RMM_TREE_LITE_HPP
