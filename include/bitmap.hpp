// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 23/4/25.
//

#ifndef CDS_BITMAP_HPP
#define CDS_BITMAP_HPP

#include <algorithm>
#include <cstdint>
#include <sdsl/int_vector.hpp>


namespace cds {

    //Similar to sdsl implementation of bitvector but without initialization
    class bitmap_reference
    {
    public:
        typedef bool value_type;
    private:
        uint64_t* const m_word;
        uint64_t m_mask;
    public:
        //! Constructor for the reference class
        /*! \param word Pointer to the corresponding 64bit word in the int_vector.
            \param offset Offset to the starting bit (offset in [0..63])
        */
        bitmap_reference(uint64_t* word, uint8_t offset):
            m_word(word),m_mask(1ULL<<offset) {};

        //! Assignment operator for the proxy class
        bitmap_reference& operator=(bool x)
        {
            if (x)
                *m_word |= m_mask;
            else
                *m_word &= ~m_mask;
            return *this;
        };

        bitmap_reference& operator=(const bitmap_reference& x)
        {
            return *this = bool(x);
        };

        //! Cast the reference to a bool
        operator bool()const
        {
            return !!(*m_word & m_mask);
        }

        bool operator==(const bitmap_reference& x)const
        {
            return bool(*this) == bool(x);
        }

        bool operator<(const bitmap_reference& x)const
        {
            return !bool(*this) && bool(x);
        }
    };

    class bitmap {
    public:
        typedef uint64_t size_type;
        typedef bool value_type;
        typedef bitmap_reference reference;
        typedef const uint8_t const_reference;

    private:
        uint64_t m_size = 0;
        uint64_t *m_data = nullptr;
        uint64_t m_capacity = 0; //capacity in bits

        void copy(const bitmap &p) {
            m_size = p.m_size;
            m_capacity = p.m_capacity;
            m_data = nullptr;
            if(m_capacity > 0) {
                size_type allocate_bytes = (((m_capacity + 63) >> 6)+1) * sizeof(uint64_t);
                m_data = (uint64_t*) std::malloc(allocate_bytes);
                if(std::memcpy(m_data, p.data(), allocate_bytes) == nullptr) {
                    throw std::bad_alloc();
                }
            }
        }

        inline size_type size2capacity(size_type size) const {
            //max(1024, 2^\ceil(log_2(size)))
            //return std::max(1024UL, (1UL << (sdsl::bits::hi(size)+1)) << 6);
            return std::max(256ULL, 1ULL << (sdsl::bits::hi(size)+1));
        }

    public:

        bitmap() = default;

        bitmap(uint64_t size) {
            m_size = size;
            m_capacity = size2capacity(m_size);
            size_type allocate_bytes = (((m_capacity + 63) >> 6)+1) * sizeof(uint64_t);
            m_data = (uint64_t*) std::malloc(allocate_bytes);
        }

        void from_sign(uint8_t sign) {
            m_size = 5;
            if(m_capacity < m_size) {
                m_capacity = size2capacity(m_size);
                m_data = (uint64_t*) std::realloc(m_data, (((m_capacity + 63) >> 6)+1) * sizeof(uint64_t));
            }
            m_data[0] = sign;
        }

        ~bitmap() {
            if(m_data != nullptr) {
                std::free(m_data);
            }
        }

        void set(uint64_t index, value_type value) {
            if (value) {
                m_data[index >> 6] |= (1ULL << (index & 0x3F));
            } else {
                m_data[index >> 6] &= ~(1ULL << (index & 0x3F));
            }
        }

        value_type get(uint64_t index) const {
            return (m_data[index >> 6] & (1ULL << (index & 0x3F))) != 0;
        }

        size_type size() const {
            return m_size;
        }

        size_type capacity() const {
            return m_capacity;
        }

        void clear() {
            m_size = 0;
        }

        void shrink_to_fit() {
            if(m_size) {
                m_data = (uint64_t*) std::realloc(m_data, (((m_size + 63) >> 6)+1) * sizeof(uint64_t));
            }else{
                std::free(m_data);
                m_data = nullptr;
            }
            m_capacity = ((m_size + 63) >> 6) << 6;
        }

        bool empty() const {
            return m_size == 0;
        }

        const uint64_t* data() const {
            return m_data;
        }

        uint64_t* data() {
            return m_data;
        }

        void resize(const size_type new_size) {
            //std::cout << "resize: " << new_size << " capacity: " << m_capacity << std::endl;
            m_size = new_size;
            if(m_size <= m_capacity) return;
            m_capacity = size2capacity(m_size);
            uint64_t bytes = (((m_capacity + 63) >> 6)+1) * sizeof(uint64_t);
            m_data = (uint64_t*) std::realloc(m_data, bytes);
            //std::cout << "done resize" << std::endl;
        }

        //! Copy constructor
        bitmap(const bitmap &p) {
            copy(p);
        }

        //! Move constructor
        bitmap(bitmap &&p) {
            *this = std::move(p);
        }

        //! Assignment move operation
        bitmap &operator=(bitmap &&p) {
            if (this != &p) {
                std::free(m_data);
                m_size = p.m_size;
                m_capacity = p.m_capacity;
                m_data = p.m_data;
                p.m_size = 0;
                p.m_capacity = 0;
                p.m_data = nullptr;
            }
            return *this;
        }

        //! Assignment operator
        bitmap &operator=(const bitmap &p) {
            if (this != &p) {
                std::free(m_data);
                copy(p);
            }
            return *this;
        }


         void copy_bits(uint64_t ptgt, const bitmap &src, uint64_t psrc, uint64_t len) {
            //std::cout << "copy_bits " << ptgt << " " << psrc << " " << len << std::endl;
            uint64_t old, mask, shift;
            const uint64_t *word_src;
            uint64_t *word_tgt;
            uint8_t off_src, off_tgt;
            // easy cases if they are similarly misaligned
            // I didn't align to 8 due to possible endianness issues
            word_tgt = m_data + (ptgt >> 6);
            word_src = src.data() + (psrc >> 6);
            off_src = psrc & 0x3F;
            off_tgt = ptgt & 0x3F;
            mask = sdsl::bits::lo_set[off_tgt];
            if (off_src == off_tgt) {
                if (off_tgt != 0) {
                    *word_tgt = (*word_tgt & mask) + (*word_src & ~mask);
                    ++word_tgt;
                    ++word_src;
                    len -= (64 - off_tgt);
                }
                std::memcpy(word_tgt, word_src, ((len + 63) / 64) * sizeof(uint64_t));
                return;
            }
            // general case, we first align the source
            //mask = (((uint64_t)1) << ptgt)-1;
            uint64_t last = ptgt + len -1;
            if (off_tgt < off_src) // first word from src fits in ptgt
            {
                // from [off_src..63] to [off_tgt..off_tgt+(63-off_src)]
                *word_tgt = (*word_tgt & mask) | ((*word_src++ >> (off_src - off_tgt)) & ~mask);
                ptgt += (64-off_src);
            } else {
                //two parts
                // part 1: from [off_src..off_src+l-1] to [off_tgt..63] in w1 (l=64-off_tgt)
                *word_tgt = (*word_tgt & mask) | ((*word_src << (off_tgt - off_src)) & ~mask);
                // part 2: from [off_src+l..63] to [0..] in w2 (l=64-off_tgt)
                *(++word_tgt) = (*word_src++ >> (off_src + (64 - off_tgt)));
                ptgt += (64-off_src);
            }
            off_tgt = ptgt & 0x3F; off_src = 0;
            /*while(ptgt + 63 <= last) { //copy full words from the source
                //std::cout << "ptgt: " << ptgt << " last:" << last << std::endl;
                *word_tgt++ = (*word_tgt & sdsl::bits::lo_set[off_tgt]) | (*word_src << off_tgt);
                *word_tgt = *word_src >> (64 - off_tgt);
                ptgt += 64;
                ++word_src;
            }
            if(ptgt <= last) { //last bits from the source
                uint64_t l = last - ptgt + 1;
                uint64_t x = (*word_src & sdsl::bits::lo_set[l]);
                //using the sdsl implementation to check if we need to move to the next word
                sdsl::bits::write_int(word_tgt, x, off_tgt,l);
            }*/
           while(ptgt <= last) { //copy full words from the source
                //std::cout << "ptgt: " << ptgt << " last:" << last << std::endl;
                *word_tgt++ = (*word_tgt & sdsl::bits::lo_set[off_tgt]) | (*word_src << off_tgt);
                *word_tgt = *word_src >> (64 - off_tgt);
                ptgt += 64;
                ++word_src;
            }
        }

        inline reference operator[](const size_type& i) {
            return reference(&m_data[i >> 6], i&0x3F);
        };

        inline const_reference operator[](const size_type& i) const {
            return (m_data[i >> 6] & (1ULL << (i & 0x3F))) != 0;
        };

        size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, const std::string name="")const {
            sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(v, name, sdsl::util::class_name(*this));
            size_type written_bytes = 0;
            sdsl::write_member(m_size, out);
            out.write((char*) m_data, ((m_size+63)/64)*sizeof(uint64_t));
            written_bytes += ((m_size+63)/64)*sizeof(uint64_t);
            sdsl::structure_tree::add_size(child, written_bytes);
            return written_bytes;
        }

        void load(std::istream& in)
        {
            sdsl::read_member(m_size, in);
            m_capacity = ((m_size + 63) >> 6) << 6;
            std::free(m_data);
            m_data = (uint64_t*) std::malloc((((m_size + 63) >> 6)+1) * sizeof(uint64_t));
            in.read((char*) m_data, ((m_size+63)/64)*sizeof(uint64_t));
        }


    };
}

#endif //CDS_BITMAP_HPP
