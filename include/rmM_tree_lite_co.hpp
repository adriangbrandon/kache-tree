//
// Created by adrian on 17/4/25.
//

#ifndef RMM_TREE_LITE_CO_HPP
#define RMM_TREE_LITE_CO_HPP

#include <cstdint>
#include <rmM_tree_algorithm_lite.hpp>
#include <tables.hpp>

#include <sdsl/bit_vectors.hpp>
#include <sdsl/select_support_mcl.hpp>
#include <sdsl/rank_support_v.hpp>

namespace cds {

    class rmM_tree_lite_co {
    public:
        typedef uint64_t size_type;
        typedef uint64_t value_type;
        //IMPORTANT: maximum depth 63
        typedef struct {
            int8_t e;
            int8_t m;
        } info_type;

    private:
        const bitmap* m_ptr_bv_louds = nullptr;
        std::vector<info_type> m_tree;
        size_type m_n; //number of LOUDS nodes
        size_type m_b; //size of block in number of LOUDS nodes
        size_type m_r; //r leaves and r-1 internal nodes of the rmM-tree
        size_type m_h; //height of the rmM-tree

        size_type m_elems; //number of ones in the leaves.

        std::vector<size_type> m_rmnd;   //indicates rank of right-most node (v value) for each level l \in [0..h]
        size_type m_lastleaf_id;  //


        //Given a leaf number k [0..r-1], computes the position of the leaf in the rmM-tree --> v
        // avoids select on A to compute leafnum
        inline size_type leafnum(size_type k) const{
            //if (k<= m_lastleaf_id) {
            return m_h + (k<<1LL) - sdsl::bits::cnt(k);
        }

        /*inline size_type leafnum_old(size_type k) const{
            //if (k<= m_lastleaf_id) {
                return m_a_select1(k+1);
        }

        //Given a position of a leaf in the rmM-tree, computes the left-to-right position of leaf i [0..r-1]
        inline size_type numleaf(size_type i) const{
            return m_a_rank1(i);   //[0..m_lastleaf]
        }

        //given child node i, at depth hp
        inline  size_type parent(size_type i, uint8_t hp) const{
            //return (i-1)/2;
            if (hp ==0) return 0; // puedo evitar chequearlo
            if (m_L[i]) { //left child
                return i-1;
            }
            return i- (1ULL << (m_h- (hp-1)) );
        }

        inline  bool is_left_child(size_type i) const{
            return (m_L[i] ==1);
        }

        inline  bool is_right_child(size_type i) const{
            return (m_L[i] == 0);
        }

        inline bool is_leaf(size_type i) const {
            return (m_A[i] == 1);
        }
        */

        inline static size_type left_child(size_type i) {
            return i+1;
        }

        //given parent node i, at depth hp
        inline  size_type right_child(size_type i, uint8_t hp) const{
            return i + (1ULL << (m_h- hp) );
        }

    /*
        //not supported efficiently  <<-- REMOVE SUPPORT EXCEPT FOR TESTING PURPOSES
        inline size_type depth(size_type i) const{
            if (is_leaf(i))
                return m_h;

            size_type d = 1;
            size_type x=left_child(i);
            while (!is_leaf(x)) {
                d++;
                x = left_child(x);
            }
            return m_h-d;
        }

    */

        inline size_type rmnd(size_type d) const {
            return m_rmnd[d];
        }


        void update_leaf(uint16_t louds, size_type i, size_type d) {
            if(d == 0) {  //FARI: 1st time we call update_leaf on m_tree[i]
                m_tree[i].e = excess_lite::data.table[louds].e;
                m_tree[i].m = excess_lite::data.table[louds].m;
                m_elems += excess_lite::data.table[louds].elems;
            }else {
                m_tree[i].m = std::min(m_tree[i].m, (int8_t) (m_tree[i].e + excess_lite::data.table[louds].m));
                m_tree[i].e = m_tree[i].e + excess_lite::data.table[louds].e;
                m_elems += excess_lite::data.table[louds].elems;
            }
        }

        void update_internal(size_type i, size_type l, size_type r) {
            //size_type l = left_child(i), r= right_child(i);
            m_tree[i].e = m_tree[l].e + m_tree[r].e;
            m_tree[i].m = std::min( m_tree[l].m, (int8_t) (m_tree[l].e + m_tree[r].m));
        }

        void update_internal_only_left (size_type i, size_type l) {
            //size_type l = left_child(i), r= right_child(i);
            m_tree[i].e = m_tree[l].e ;//+ m_tree[r].e;
            m_tree[i].m = m_tree[l].m; //std::min( m_tree[l].m, (int8_t) (m_tree[l].e + m_tree[r].m));
        }

        /***********************************************************************/
        /**  PENDING ----------- FARI --------------------------------------- **/
        /***********************************************************************
         * @param v current node in the rmM_tree
         * @param k current leaf in the rmM_tree
         * @param p Position of the LOUDS signature in the bitvector
         * @param word Pointer withing louds->data(), initially to its beginning but modified on read_int_and_move.
         * @param off position to read from louds->data().
         * @param LL indicates that last leave (k=m_r) was already processed: ==> initially=0. Set to 1 upon LL processed.
         * @param d level of v in the rmM_tree (0=bottom, m_h=root)
         * @return nothing
         */
        //initial call ==> build_rec(0, 0, 0, 0, LL=0, d=m_h);

        void build_rec(size_type &v, size_type &k, size_type &p,
                       const uint64_t* &word, uint8_t &off,  // offset in word.
                       size_type &LL, const size_type d) {
            size_type i;
            uint16_t louds;
            //const uint64_t* word = m_ptr_bv_louds->data();

            size_type beg, end;
            if ( (k<m_r) && (d==0)) {  // A LEAF.
                i=v;  //i = leafnum(k);

                //steps to update the leaf's data (updateleaf using louds...)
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

                v++; k++;
                if (k==m_r) {
                    LL=1;  //mark that we have processed all the leaves
                    m_rmnd[m_h-d]= i;  // recall now i= v-1 (because v was increased)
                    m_tree[i+1].m = INT32_MAX;
                           // NON ENTENDO XQ isto era necesario, pero realmente o que mete é un -1 (e nunca se toca)
                           // FARI:: XA NON FAI FALLA. XQ isto só era cando a última folla no rmMtree en anchura (Gonzalo's)
                           //        tiña un v impar, e por iso non existía a folla v+1 (que debía ser inicializada)
                           //        para que ao calcular o .m do pai todo funcionase sen consideralo un caso particular.
                           // pero agora xa non é necesario gracias ao update_internal_only_left...
                    m_lastleaf_id = i;
                }
                return;
            }

            // INTERNAL NODE:
            size_type left, right;
            i=v;
            left = ++v;
            build_rec(v ,k,p,word, off,LL, d-1);
            if (LL==1) {
                //last leaf processed = true ==> no more branch to right is needed
                m_rmnd[m_h -d] = i;
                update_internal_only_left(i, left); right = 999999;
                return;
            }

            right=v;
            build_rec(v ,k,p,word,off,LL, d-1);
            update_internal(i, left, right);
            if (LL==1) {
                m_rmnd[m_h -d] = i;  //no more internal nodes to the right of i
            }
        }

        void build(const bitmap* bv_louds, size_type b) {
            //std::cout << "build rmM_tree_lite_co called () .." << std::endl;

            if (bv_louds->empty()) return;
            //1. Init variables
            m_ptr_bv_louds = bv_louds;
            m_b = b;
            m_n = m_ptr_bv_louds->size()/excess_lite::node_length;
            m_r = (m_n + m_b - 1) / m_b; //ceil of n/b
            m_h =  std::ceil(std::log2(m_r));
            m_elems = 0;  // to be increased in update_leaf()


            //2. Allocate the tree
            m_tree.resize(2*m_r+m_h);
            //m_tree[2*m_r-1].m = INT32_MAX;
            m_rmnd.resize(m_h+1);

            //3. building the tree recursively
            const uint64_t* word = m_ptr_bv_louds->data();
            uint8_t off = 0;
            size_type k =0, v=0, p=0, LL=0;

            build_rec(v,k,p, word, off, LL, m_h);  // d is passed by copy = m_h

            //print();
        }



        void copy(const rmM_tree_lite_co& other) {
            m_ptr_bv_louds = other.m_ptr_bv_louds;
            m_tree = other.m_tree;
            m_n = other.m_n;
            m_b = other.m_b;
            m_r = other.m_r;
            m_h = other.m_h;
            m_elems = other.m_elems;

            m_rmnd = other.m_rmnd;
            m_lastleaf_id = other.m_lastleaf_id;
        }

    public:
        rmM_tree_lite_co() = default;

        rmM_tree_lite_co(const bitmap* bv_louds, size_type b) {
            build(bv_louds, b);
        }

        void rebuild(const bitmap* bv_louds, size_type b) {
            build(bv_louds, b);
        }

        rmM_tree_lite_co(const rmM_tree_lite_co& other) {
            copy(other);
        }

        rmM_tree_lite_co(rmM_tree_lite_co&& other) {
            *this = std::move(other);
        }

        rmM_tree_lite_co& operator=(const rmM_tree_lite_co& other) {
            if(this != &other) {
                copy(other);
            }
            return *this;
        }

        rmM_tree_lite_co& operator=(rmM_tree_lite_co&& other) {
            if(this != &other) {
                m_tree = std::move(other.m_tree);
                m_ptr_bv_louds = other.m_ptr_bv_louds;
                m_n = other.m_n;
                m_b = other.m_b;
                m_r = other.m_r;
                m_h = other.m_h;
                m_elems = other.m_elems;

                m_rmnd = std::move(other.m_rmnd);
                m_lastleaf_id = other.m_lastleaf_id;

            }
            return *this;
        }

        void swap(rmM_tree_lite_co& other) {
            std::swap(m_ptr_bv_louds, other.m_ptr_bv_louds);
            std::swap(m_tree, other.m_tree);
            std::swap(m_n, other.m_n);
            std::swap(m_b, other.m_b);
            std::swap(m_r, other.m_r);
            std::swap(m_h, other.m_h);
            std::swap(m_elems,other.m_elems);
            std::swap(m_rmnd, other.m_rmnd);
            std::swap(m_lastleaf_id, other.m_lastleaf_id);


        }

        void set_vector(const bitmap* bp) {
            m_ptr_bv_louds = bp;
        }

        void print() {
            size_type i = 0;
            /*
            for(auto &e : m_tree) {
                std::cout << "Node " << i << ": ";
                std::cout << (int32_t)e.e << " " << (int32_t) e.m << " " << std::endl;
                //std::cout << e.e << " " << e.m << " " << e.M << " " << e.n << std::endl;
                ++i;
            }
            */
            std::cout << "m_n = " << m_n << std::endl;
            std::cout << "m_r = " << m_r << std::endl;
            std::cout << "m_h = " << m_h << std::endl;
            std::cout << "m_b = " << m_b << std::endl;
            std::cout << "m_elems = " << m_elems << std::endl;
            std::cout << "m_lastleaf_id = " << m_lastleaf_id << std::endl;

            std::cout << "... " << std::endl;
            for (auto i = 0; i <= m_h; ++i) {
                std::cout << "rmnd[" << i << "] = " << m_rmnd[i] << std::endl;
            }

            std::cout << "m_lastleaf_id = " << m_lastleaf_id << std::endl;

        }


/*******************************************************************************************************************/
/* for version 5 of fwd-search */
        inline  static bool iss_left_child(uint64_t k)  {
            return (k & 0x1)==0 ;
        }
        inline static bool iss_right_child(uint64_t k)  {
            return (k & 0x1)== 1;
        }


        //given child node i, at depth hp
        inline  size_type parent_of_vp1(size_type i, uint8_t hp, bool islft) const{
            //return (i-1)/2;
            //if (hp ==0) return 0; // puedo evitar chequearlo
            if (islft) { //left child
                return i-1;
            }
            return i- (1ULL << (m_h- (hp-1)) );
        }

/**
         * @param i Position of the LOUDS signature in the bitvector
         * @param d Relative excess
         * @param delta Skips delta open parentheses in the DFUDS representation of the LOUDS signature
         * @return The position of the LOUDS signature in the bitvector with the excess d
         */
        // vp1 aims for v+1 value in Gonzalo's book (next node to the right level-wise
       //size_type fwdsearch_const_time_next_to_right_no_L_bitmap_needed(size_type i, int64_t d, size_type delta = 1) const {    //version 4 on 2026/03/13
       //size_type fwdsearch_V5(size_type i, int64_t d, size_type delta = 1) const {    //version 5 on 2026/03/25
        size_type fwdsearch(size_type i, int64_t d, size_type delta = 1) const {
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = std::min((k+1) * m_b * excess_lite::node_length, m_ptr_bv_louds->size());
            auto r = fwdblock_delta(m_ptr_bv_louds, i, delta, d, limit);
            if(r.d == d) {
                return r.j;
            }

            uint64_t kv=k, prevkv;

            auto v = leafnum(k); //position in the tree of the leaf k
            //auto l = depth(v);
            auto l = m_h;
            int64_t d_i = r.d;

            if (v == rmnd(l)) return m_n*excess_lite::node_length;  //end of louds array

            // bottom-up traversal
            size_type nh;  // it will keep the rank (among leaves) of left-most leaf of the subtree of vp1
            {
                size_type vp1, vp, prev_v, rnk=k;
                bool islftvp1;

                nh  = k+1; /** @@ AVOID COMPUTING FINAL NUM_LEAF **/
                if (iss_right_child(kv)) {
                    //vp1= m_a_select1(k+1+1);
                    vp1=leafnum(k+1);  //avoids select on A
                    //rnk-=1; /*TO AVOID COMPUTING RANK we update:  rnk -= 1ULL << (m_h- l); */
                    //nh=vp1; /** @@ AVOID COMPUTING FINAL NUM_LEAF **/
                }
                else {
                    vp1 = v+1;
                    //nh  = rnk+1; /** @@ AVOID COMPUTING FINAL NUM_LEAF **/
                }


                //while(v < rmnd(l) && d_i + m_tree[vp1].m > d) {
                while( d_i + m_tree[vp1].m > d) {
                    prev_v=v;   //v prior to set v = parent(v)
                    prevkv=kv;

                    if (iss_left_child(kv)) {
                        d_i += m_tree[vp1].e;

                        v--; // parent of left child (v)
                        islftvp1=false;   //opposite of v
                    }
                    else {
                        v=  v- (1ULL << (m_h- (l-1)) ); //parent of right child (v) at depth l.
                        islftvp1=true; //opposite of v

                        rnk -= 1ULL << (m_h- (l)); /*TO AVOID COMPUTING RANK we update:  rnk -= 1ULL << (m_h- l);  NOTE l not decreased yet */
                    }
                    //v = parent(v,l);  //already computed above
                    --l;
                    kv>>=1ULL;  //shift 1 level up

                    if (v < rmnd(l)) {
                        /*if (iss_right_child(prevkv)) {  //no longer need as rnk is updated each time we come upwards from a right-child
                            //updates rnk for parent (rank of the leftmost-leaf in subtree of internal node v))
                            rnk = m_a_rank1(v);
                        }*/

                        //vp1 = parent(vp1,l+1);
                        vp1 = parent_of_vp1(vp1,l+1,islftvp1);
                        if (v == vp1) {
                            nh  = rnk;   //
                            //nh = m_a_rank1.rank(v); //already computed (only if prev_v was a right child!! )
                            nh += 1ULL << (m_h- l);
                            if (nh+1 >=m_r) {
                                vp1 = rmnd(l);
                            }
                            else {
                                //vp1 = m_a_select1(nh+1) -(m_h -l);
                                vp1=leafnum(nh) - (m_h -l);   //avoids select on m_a
                            }
                        }
                        //else {
                        //      vp1 is already the next node to the right of v
                        //      nh is already up-to-date (rank of leftmost leaf of vp1)
                        //      }

                    }
                    else {  //will break while loop as  "NOT (v < rmnd(l))"
                         return m_n*excess_lite::node_length;  //end of louds array
                        //vp1=v;
                        //break;
                    }
                } //end while bottom-up traversal

            //after bottom-up traversal
            //if (v == rmnd(l)) return m_n*excess_lite::node_length;  //end of louds array
            v = vp1;
            }

            //nh >>= (m_h -l);
            //nh <<= (m_h -l);

            //while (!is_leaf(v)) { //v is an internal node                                       // TO_DO: realmente puedo cambiarlo por mirar si llego a l == m_h
            while (l<m_h) { //v is an internal node                                       // TO_DO: realmente puedo cambiarlo por mirar si llego a l == m_h
                if (d_i + m_tree[left_child(v)].m <= d) {
                    v = left_child(v);
                    //nh does not change
                }else {
                    d_i += m_tree[left_child(v)].e;
                    v = right_child(v,l);
                    nh += 1ULL << (m_h- (l+1));  /** @@ AVOID COMPUTING FINAL NUM_LEAF **/
                }
                ++l;  //next level (needed for right_child call)
            }
            k=nh; /** @@ AVOID COMPUTING FINAL NUM_LEAF **/
            //k = numleaf(v);

            r = fwdblock_delta(m_ptr_bv_louds, k * m_b * excess_lite::node_length, 0, d - d_i,
                (k+1) * m_b * excess_lite::node_length);
            return r.j;
        }


        /*
        size_type fwdsearch20(size_type i, int64_t d, size_type delta = 1) const {
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = std::min((k+1) * m_b * excess_lite::node_length, m_ptr_bv_louds->size());
            auto r = fwdblock20_delta(m_ptr_bv_louds, i, delta, d, limit);
            if(r.d == d) {
                return r.j;
            }
            auto v = leafnum(k); //position in the tree of the leaf
            //auto l = depth(v);
            auto l = m_h;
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
*/

        /**
         * @param i Position of the LOUDS signature in the bitvector
         * @param d Relative excess
         * @param mv_next Moves to the next bit in the DFUDS representation. In some cases, that means
         * moving to the next LOUDS signature
         * @return The position of the LOUDS signature in the bitvector with the excess d or the next one, if mv_next=true.
         */
    /*    size_type bwdsearch(size_type i, int64_t d, bool mv_next = false) const {
            auto node = i / excess_lite::node_length;
            auto k = node / m_b;
            auto limit = k * m_b * excess_lite::node_length;
            auto r = bwdblock(m_ptr_bv_louds, i, d, limit, true);
            if(r.d == d) {
                if(mv_next && r.last_bit) return r.j + excess_lite::node_length;
                return r.j;
            }
            auto v = leafnum(k); //position in the tree of the leaf
            //auto l = depth(v);
            auto l = m_h;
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
     */
        size_type serialize(std::ostream& out, sdsl::structure_tree_node* v=nullptr, const std::string name="")const{
            sdsl::structure_tree_node* child = sdsl::structure_tree::add_child(v, name, sdsl::util::class_name(*this));
            size_type written_bytes = 0;

            //sdsl::bit_vector x; x.serialize(out, child, "x");  // x é o nome que lle dou á propiedad.

            written_bytes += sdsl::write_member(m_n, out, child, "n");
            written_bytes += sdsl::write_member(m_b, out, child, "b");
            written_bytes += sdsl::write_member(m_r, out, child, "r");
            written_bytes += sdsl::write_member(m_h, out, child, "h");
            //written_bytes += sdsl::write_member(m_elems, out, child, "h");
            written_bytes += sdsl::write_member(m_elems, out, child, "elems");

            written_bytes += sdsl::write_member(m_lastleaf_id, out, child, "lastleaf_id");

            written_bytes += sdsl::serialize_vector(m_tree, out, child, "tree");
            written_bytes += sdsl::serialize_vector(m_rmnd, out, child, "rmnd");
            return written_bytes;
        }
        void load(std::istream& in, const bitmap* v=nullptr){
            sdsl::read_member(m_n, in);
            sdsl::read_member(m_b, in);
            sdsl::read_member(m_r, in);
            sdsl::read_member(m_h, in);
            sdsl::read_member(m_elems, in);

            sdsl::read_member(m_lastleaf_id, in);

            // también serviría así --> m_tree.resize(m_lastleaf_id+1 +1);  // el último 1 para poder meter el "nodo extra al final"
            m_tree.resize(2*m_r+m_h);
            m_rmnd.resize(m_h+1);
            sdsl::load_vector(m_tree, in);
            sdsl::load_vector(m_rmnd, in);
            m_ptr_bv_louds = v;
            //sdsl::bit_vector x;
            //x.load(in);
            //print();
        };

        // VER LOAD / SAVE DE RANK/SELECT AQUI https://github.com/adriangbrandon/cltj/blob/master/include/trie/cltj_compact_trie.hpp


        //returns the number of points in the louds of the leaves of the tree
        size_type get_elems() {
            return m_elems;
        }


    };

}
#endif //RMM_TREE_LITE_CO_HPP
