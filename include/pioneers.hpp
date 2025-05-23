//
// Created by adrian on 21/5/25.
//

#ifndef PIONEERS_HPP
#define PIONEERS_HPP

#include <bitmap.hpp>
#include <tables.hpp>
#include <cstdint>
#include <sdsl/rrr_vector.hpp>
#include <rmM_tree_algorithm_lite.hpp>

namespace cds {

    template<class bitmap_t = sdsl::rrr_vector<127>>
    class pioneers {

    public:
        typedef uint64_t size_type;
        typedef uint64_t value_type;
        typedef bitmap_t bitmap_type;
        typedef typename bitmap_type::rank_1_type rank_type;

    private:
        const bitmap* m_ptr_bv_louds = nullptr;
        size_type m_n; //number of LOUDS nodes
        size_type m_b; //size of block in number of LOUDS nodes
        size_type m_r; //number of blocks
        //marks the position of the pioneers in a node
        //the i-th node starts at 4i
        //to get the position of the pioneer previous to t-th child in the i-th node, we do:
        //4*i+(c-t); where c is the number of children
        bitmap_type m_pioneers;
        rank_type m_rank;
        sdsl::int_vector<> m_close;
        std::vector<int8_t> m_excess;

        size_type m_elems; //number of ones in the leaves.

        void build(const bitmap* bv_louds, size_type b) {
            m_ptr_bv_louds = bv_louds;
            m_b = b;
            m_n = bv_louds->size()/excess_lite::node_length;
            m_r = (m_n + m_b - 1) / m_b; //ceil of n/b
            m_excess.resize(m_r+1, 0); //+1 to avoid ifs
            m_elems = 0;
            m_close.width(sdsl::bits::hi(m_r)+1);

            uint16_t louds;
            uint8_t c;
            const uint64_t* word = m_ptr_bv_louds->data();
            uint8_t off = 0;
            int8_t e = 0;
            size_type b_beg;
            std::pair<size_type, uint8_t> op;
            std::stack<std::pair<size_type, uint8_t>> open;
            std::set<std::pair<size_type, size_type>> blocks;
            sdsl::bit_vector pioneer_bitmap(4*m_n, 0);
            for (size_type b_end = 0; b_end < m_r; ++b_end) {
                m_excess[b_end] = e;
                std::map<size_type, size_type> map;
                for (uint64_t i=b_end*m_b; i < std::min((b_end+1)*m_b, m_n); ++i) {
                    louds = sdsl::bits::read_int_and_move(word, off, excess_lite::node_length);
                    c = sdsl::bits::cnt(louds >> 1);
                    e += excess_lite::data.table[louds].e;
                    if (louds & 0x1) { //last internal node; close all in the current node and one from a previous node
                        op = open.top(); open.pop();
                        b_beg = op.first / m_b;
                        if (b_beg < b_end) {
                            map[b_beg] = 4*op.first + op.second; //the last one is the leftmost
                        }
                        m_elems += c;
                    }else {
                        for (size_type offset = 0; offset < c-1; ++offset) { // I didn't add the last one because it is followed by a closing parenthesis
                            open.emplace(i, offset);
                        }
                    }
                }
                for (std::map<size_type, size_type>::const_iterator it = map.begin(); it != map.end(); ++it) {
                    // open parentheses
                    pioneer_bitmap[it->second] = 1;
                    blocks.emplace(it->second, b_end);
                }
            }
            m_close.resize(blocks.size());
            b_beg = 0;
            for (const auto &block : blocks) {
                m_close[b_beg++] = block.second;
            }
            m_pioneers = bitmap_type(pioneer_bitmap);
            sdsl::util::init_support(m_rank, &m_pioneers);

            /*std::cout << "======= RRR =======" << std::endl;
            std::cout << "pioneros: " << m_close.size() << std::endl;
            std::cout << "nodos: " << m_n << std::endl;
            std::cout << "bloques (n/b): " << m_r << std::endl;
            std::cout << "estructura (bytes): " << sdsl::size_in_bytes(m_pioneers) << std::endl;
            std::cout << "======= CLOSE =======" << std::endl;
            std::cout << "width: " << (uint) m_close.width() << std::endl;
            std::cout << "size: " << m_close.size() << std::endl;
            std::cout << "estructura (bytes): " << sdsl::size_in_bytes(m_close) << std::endl;
            std::cout << "======= EXCESS =======" << std::endl;
            std::cout << "width: " << 8 << std::endl;
            std::cout << "size: " << m_excess.size() << std::endl;
            std::cout << "estructura (bytes): " << sdsl::size_in_bytes(m_excess) << std::endl;*/

        }

        void copy(const pioneers& other) {
            m_n = other.m_n;
            m_b = other.m_b;
            m_r = other.m_r;
            m_excess = other.m_excess;
            m_close = other.m_close;
            m_ptr_bv_louds = other.m_ptr_bv_louds;
            m_pioneers = other.m_pioneers;
            m_rank = other.m_rank;
            m_rank.set_vector(&m_pioneers);
            m_elems = other.m_elems;
        }

    public:

        pioneers() = default;

        pioneers(const bitmap* bv_louds, size_type b) {
            build(bv_louds, b);
        }

        //pre: d = -1
        size_type fwdsearch(size_type i, int32_t d, size_type delta = 1) const {
            d = -1; //IMPORTANT: just works with d=-1
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = std::min((k+1) * m_b * excess_lite::node_length, m_ptr_bv_louds->size());
            auto r = cds::fwdblock_delta(m_ptr_bv_louds, i, delta, d, limit);
            if(r.d == d) {
                return r.j;
            }
            auto d_i = m_excess[k+1] - r.d;
            k = m_close[m_rank(i/excess_lite::node_length*4+delta)-1];
            r = fwdblock_delta(m_ptr_bv_louds, k * m_b * excess_lite::node_length, 0, d_i-m_excess[k]-1,
                (k+1) * m_b * excess_lite::node_length);
            return r.j;
        }

        size_type fwdsearch20(size_type i, int32_t d, size_type delta = 1) const {
            d = -1; //IMPORTANT: just works with d=-1
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = std::min((k+1) * m_b * excess_lite::node_length, m_ptr_bv_louds->size());
            auto r = cds::fwdblock20_delta(m_ptr_bv_louds, i, delta, d, limit);
            if(r.d == d) {
                return r.j;
            }
            auto d_i = m_excess[k+1] - r.d;
            k = m_close[m_rank(i/excess_lite::node_length*4+delta)-1];
            r = fwdblock20_delta(m_ptr_bv_louds, k * m_b * excess_lite::node_length, 0, d_i-m_excess[k]-1,
                (k+1) * m_b * excess_lite::node_length);
            return r.j;
        }


        //! Copy constructor
        pioneers(const pioneers &o) {
            copy(o);
        }

        //! Move constructor
        pioneers(pioneers &&o) {
            *this = std::move(o);
        }

        //! Copy Operator=
        pioneers &operator=(const pioneers &o) {
            if (this != &o) {
                copy(o);
            }
            return *this;
        }

        //! Move Operator=
        pioneers &operator=(pioneers &&other) {
            if (this != &other) {
                m_n = other.m_n;
                m_b = other.m_b;
                m_r = other.m_r;
                m_ptr_bv_louds = other.m_ptr_bv_louds;
                m_excess = std::move(other.m_excess);
                m_close = std::move(other.m_close);
                m_pioneers = std::move(other.m_pioneers);
                m_rank = std::move(other.m_rank);
                m_rank.set_vector(&m_pioneers);
                m_elems = other.m_elems;
            }
            return *this;
        }

        void swap(pioneers &o) {
            std::swap(m_n, o.m_n);
            std::swap(m_b, o.m_b);
            std::swap(m_r, o.m_r);
            std::swap(m_ptr_bv_louds, o.m_ptr_bv_louds);
            m_excess.swap(o.m_excess);
            m_close.swap(o.m_close);
            m_pioneers.swap(o.m_pioneers);
            sdsl::util::swap_support(m_rank, o.m_rank, &m_pioneers, &o.m_pioneers);
            std::swap(m_elems, o.m_elems);
        }

        void set_vector(const bitmap* bp) {
            m_ptr_bv_louds = bp;
        }

        void print() {
            std::cout << "Excess: " << std::endl;
            for (size_type i = 0; i < m_excess.size(); ++i) {
                std::cout << m_excess[i] << " ";
            }
            std::cout << std::endl;
            std::cout << "Blocks: " << std::endl;
            for (size_type i = 0; i < m_close.size(); ++i) {
                std::cout << m_close[i] << " ";
            }
            std::cout << std::endl;
            std::cout << "Pioneers: " << std::endl;
            for (size_type i = 0; i < m_pioneers.size(); ++i) {
                if (i % 4 == 0) std::cout << "|";
                std::cout << m_pioneers[i] << " ";

            }
            std::cout << std::endl;
        }

        size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, const std::string name="")const{
            sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(v, name, sdsl::util::class_name(*this));
            size_type written_bytes = 0;
            written_bytes += sdsl::write_member(m_n, out, child, "n");
            written_bytes += sdsl::write_member(m_b, out, child, "b");
            written_bytes += sdsl::write_member(m_r, out, child, "r");
            written_bytes += sdsl::write_member(m_elems, out, child, "elems");
            written_bytes += m_pioneers.serialize(out, child, "pioneers");
            written_bytes += m_rank.serialize(out, child, "rank");
            //sdsl::write_member(m_close.size(), out, child, "close_size");
            //written_bytes += sdsl::serialize_vector(m_close, out, child, "close");
            written_bytes += m_close.serialize(out, child, "close");
            written_bytes += sdsl::serialize_vector(m_excess, out, child, "excess");
            return written_bytes;
        }

        void load(std::istream& in, const bitmap* v=nullptr){
            sdsl::read_member(m_n, in);
            sdsl::read_member(m_b, in);
            sdsl::read_member(m_r, in);
            sdsl::read_member(m_elems, in);
            m_pioneers.load(in);
            m_rank.load(in);
            m_rank.set_vector(&m_pioneers);
            m_close.load(in);
            m_excess.resize(m_r+1);
            sdsl::load_vector(m_excess, in);
            m_ptr_bv_louds = v;
        };

        //returns the number of points in the louds of the leaves of the tree
        size_type get_elems() {
            return m_elems;
        }
    };
}

#endif //PIONEERS_HPP
