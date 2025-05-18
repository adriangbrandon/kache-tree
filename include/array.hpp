//
// Created by adrian on 17/5/25.
//

#ifndef ARRAY_HPP
#define ARRAY_HPP

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <sdsl/bits.hpp>
#include <sdsl/int_vector.hpp>

namespace cds {

    template<class T>
    class array {

    public:
        typedef T value_type;
        typedef uint64_t size_type;
    private:
        size_type m_size = 0;
        value_type *m_data = nullptr;
        size_type m_capacity = 0; //capacity in bits


        void copy(const array &p) {
            m_size = p.m_size;
            m_capacity = p.m_capacity;
            m_data = nullptr;
            if(m_capacity > 0) {
                size_type allocate_bytes = m_capacity * sizeof(value_type);
                m_data = (value_type*) std::malloc(allocate_bytes);
                if(std::memcpy(m_data, p.data(), allocate_bytes) == nullptr) {
                    throw std::bad_alloc();
                }
            }
        }

        inline size_type size2capacity(size_type size) const {
            //max(1024, 2^\ceil(log_2(size)))
            //return std::max(1024UL, (1UL << (sdsl::bits::hi(size)+1)) << 6);
            return std::max(64UL, 1UL << (sdsl::bits::hi(size)+1));
        }

    public:

        array() = default;

        array(uint64_t size) {
            m_size = size;
            m_capacity = size2capacity(m_size);
            size_type allocate_bytes = m_capacity * sizeof(value_type);
            m_data = (value_type*) std::malloc(allocate_bytes);
        }


        ~array() {
            if(m_data != nullptr) {
                std::free(m_data);
            }
        }

        inline value_type& operator[](const size_type& i) {
            return *(this->m_data+i);
        };

        inline value_type operator[](const size_type& i) const {
            return m_data[i];
        };

        size_type size() const {
            return m_size;
        }

        size_type capacity() const {
            return m_capacity;
        }

        void clear() {
            m_size = 0;
        }

        bool empty() const {
            return m_size == 0;
        }

        const value_type* data() const {
            return m_data;
        }

        value_type* data() {
            return m_data;
        }

        void resize(const size_type new_size) {
            //std::cout << "resize: " << new_size << " capacity: " << m_capacity << std::endl;
            m_size = new_size;
            if(m_size < m_capacity) return;
            m_capacity = size2capacity(m_size);
            m_data = (value_type*) std::realloc(m_data, m_capacity * sizeof(value_type));
            //std::cout << "done resize" << std::endl;
        }

        void push_back(const value_type& val) {
            ++m_size;
            if (m_size > m_capacity) {
                m_capacity = size2capacity(m_size);
                m_data = (value_type*) std::realloc(m_data, m_capacity * sizeof(value_type));
            }
            m_data[m_size-1] = val;
        }

        void push_back(const array& arr, const size_type start, const size_type len) {
            auto aux = m_size;
            m_size += len;
            if (m_size > m_capacity) {
                m_capacity = size2capacity(m_size);
                m_data = (value_type*) std::realloc(m_data, m_capacity * sizeof(value_type));
            }
            std::memcpy(m_data+aux, arr.data() + start, len * sizeof(value_type));
        }

        //! Copy constructor
        array(const array &p) {
            copy(p);
        }

        //! Move constructor
        array(array &&p) {
            *this = std::move(p);
        }

        //! Assignment move operation
        array &operator=(array &&p) {
            if (this != &p) {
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
        array &operator=(const array &p) {
            if (this != &p) {
                copy(p);
            }
            return *this;
        }

    };

}

#endif //ARRAY_HPP