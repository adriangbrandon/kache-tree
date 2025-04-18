//
// Created by adrian on 17/4/25.
//

#ifndef RMM_TREE_HPP
#define RMM_TREE_HPP
#include <cstdint>
#include <sdsl/bit_vectors.hpp>
#include <rmM_tree_algorithm.hpp>


namespace cds {

    class rmM_tree {
    public:
        typedef uint64_t size_type;
        typedef uint64_t value_type;
        typedef struct {
            int32_t e;
            int32_t m;
            int32_t M;
            uint32_t n;
        } info_type;

    private:
        const sdsl::bit_vector* m_ptr_bv_louds = nullptr;
        std::vector<info_type> m_tree;
        size_type m_n; //number of LOUDS nodes
        size_type m_b; //size of block in number of LOUDS nodes
        size_type m_r; //r leaves and r-1 internal nodes of the rmM-tree
        size_type m_h; //height of the rmM-tree


        //Given a leaf number k [0..r-1], computes the position of the leaf in the rmM-tree
        inline size_type leafnum(size_type k) const{
            if (k < 2*m_r - (1 << m_h)) {
                return (1 << m_h) - 1 + k;
            }
            return (1 << m_h) - 1 - m_r + k;
        }

        //Given a position of a leaf in the rmM-tree, computes the left-to-right position of leaf i [0..r-1]
        inline size_type numleaf(size_type i) const{
            if (i >= (1 << m_h)-1) {
                return i - (1 << m_h)-1;
            }
            return i - (1 << m_h)-1 + m_r;
        }

        void update_leaf(uint16_t louds, size_type i, size_type d, bool first) {
            if(d == 0) {
                m_tree[i].e = excess::data.table[louds].e + first;
                if(first) {
                    m_tree[i].n = 2; // 2 minimum in the fake node
                    m_tree[i].m = 1; // the minimum of the fake node
                    if(1 == excess::data.table[louds].m+1) {
                        m_tree[i].n += excess::data.table[louds].n;
                    }else if (excess::data.table[louds].m+1 < 1){
                        m_tree[i].n = excess::data.table[louds].n;
                        m_tree[i].m = excess::data.table[louds].m+1;
                    }
                    m_tree[i].M = std::max(2, excess::data.table[louds].M+1);
                }else {
                    m_tree[i].m = excess::data.table[louds].m;
                    m_tree[i].M = excess::data.table[louds].M;
                    m_tree[i].n = excess::data.table[louds].n;
                }

            }else {
                if (m_tree[i].e + excess::data.table[louds].m < m_tree[i].m) {
                    m_tree[i].m = m_tree[i].e + excess::data.table[louds].m;
                    m_tree[i].n = excess::data.table[louds].n;
                }else if (m_tree[i].e + excess::data.table[louds].m == m_tree[i].m) {
                    m_tree[i].n += excess::data.table[louds].n;
                }
                if (m_tree[i].M < m_tree[i].e + excess::data.table[louds].M) {
                    m_tree[i].M = m_tree[i].e + excess::data.table[louds].M;
                }
                m_tree[i].e = m_tree[i].e + excess::data.table[louds].e;
            }
        }

        void update_internal(size_type i) {
            size_type l = 2*i+1, r= 2*i+2;
            m_tree[i].e = m_tree[l].e + m_tree[r].e;
            if(m_tree[l].m < m_tree[l].e + m_tree[r].m) {
                m_tree[i].m = m_tree[l].m;
                m_tree[i].n = m_tree[l].n;
            }else {
                m_tree[i].m = m_tree[l].e + m_tree[r].m;
                if (m_tree[l].m > m_tree[l].e + m_tree[r].m) {
                    m_tree[i].n = m_tree[r].n;
                }else {
                    m_tree[i].n = m_tree[l].n + m_tree[r].n;
                }
            }
            m_tree[i].M = std::max(m_tree[l].M, m_tree[l].e + m_tree[r].M);
        }

        void build(const sdsl::bit_vector* bv_louds, size_type b) {

            //1. Init varaibles
            m_ptr_bv_louds = bv_louds;
            m_b = b;
            m_n = m_ptr_bv_louds->size()/excess::node_length;
            m_r = (m_n + m_b - 1) / m_b; //ceil of n/b
            m_h =  std::ceil(std::log2(m_r));

            //2. Allocate the tree
            m_tree.resize(2*m_r-1);
            //3. Building the leaves
            int64_t i;
            uint16_t louds;
            uint8_t off = 0;
            const uint64_t* word = m_ptr_bv_louds->data();
            for(size_type k = 0; k < m_r; ++k) {
                i = leafnum(k);
                size_type d = 0;
                while(d + excess::chunk_length < m_b * excess::node_length) {
                    louds = sdsl::bits::read_int_and_move(word, off, excess::chunk_length);
                    update_leaf(louds, i, d, k==0);
                    d += excess::chunk_length;
                }
                if(d < m_b * excess::node_length) {
                    louds = sdsl::bits::read_int_and_move(word, off, m_b * excess::node_length - d);
                    update_leaf(louds, i, d, k==0);
                }
            }

            //4. Building internal nodes
            for(i = m_r-2; i >= 0; --i) {
                update_internal(i);
            }

        }

        void copy(const rmM_tree& other) {
            m_ptr_bv_louds = other.m_ptr_bv_louds;
            m_tree = other.m_tree;
            m_n = other.m_n;
            m_b = other.m_b;
            m_r = other.m_r;
            m_h = other.m_h;
        }


    public:

        rmM_tree(const sdsl::bit_vector* bv_louds, size_type b) {
            build(bv_louds, b);
        }

        rmM_tree(const rmM_tree& other) {
            copy(other);
        }

        rmM_tree(rmM_tree&& other) {
            *this = std::move(other);
        }

        rmM_tree& operator=(const rmM_tree& other) {
            if(this != &other) {
                copy(other);
            }
            return *this;
        }

        rmM_tree& operator=(rmM_tree&& other) {
            if(this != &other) {
                m_ptr_bv_louds = other.m_ptr_bv_louds;
                m_tree = std::move(other.m_tree);
                m_n = other.m_n;
                m_b = other.m_b;
                m_r = other.m_r;
                m_h = other.m_h;
            }
            return *this;
        }

        void swap(rmM_tree& other) {
            std::swap(m_ptr_bv_louds, other.m_ptr_bv_louds);
            std::swap(m_tree, other.m_tree);
            std::swap(m_n, other.m_n);
            std::swap(m_b, other.m_b);
            std::swap(m_r, other.m_r);
            std::swap(m_h, other.m_h);
        }


        void print() {
            size_type i = 0;
            for(auto &e : m_tree) {
                std::cout << "Node " << i << ": ";
                std::cout << e.e << " " << e.m << " " << e.M << " " << e.n << std::endl;
                ++i;
            }
        }

    };

}
#endif //RMM_TREE_HPP
