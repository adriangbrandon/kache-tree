#include <iostream>
#include <rmM_tree_algorithm_lite.hpp>
#include <rmM_tree_lite.hpp>

int main() {


     std::cout << (uint) cds::excess_lite::data.table[200].e << std::endl;
     std::cout << (uint) cds::excess_lite::data.table[200].m << std::endl;

    std::cout << "===============" << std::endl;
    sdsl::bit_vector bva;
    cds::bitmap bv(50);
    for(uint i = 0; i < 50; ++i) {
        bv[i] = 0;
    }
    bv[1] = 1; bv[2] = 1;
    bv[6] = 1; bv[7]=1; bv[9]=1; bv[12] = 1; bv[13] = 1;
    bv[15] = 1; bv[18] = 1; bv[19] = 1; bv[20] = 1;
    bv[22] = 1; bv[23] = 1; bv[24] = 1; bv[28] = 1;
    bv[30] = 1; bv[31] = 1; bv[33] = 1; bv[37] = 1;
    bv[39] = 1; bv[40] = 1, bv[41] = 1; bv[45] = 1;
    bv[46] = 1; bv[49] = 1;

    std::cout << "Children of 5" << std::endl;
    auto r = cds::fwdblock_delta(&bv, 5, 3, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock_delta(&bv, 5, 2, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock_delta(&bv, 5, 1, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Children of 10" << std::endl;
    r = cds::fwdblock_delta(&bv, 10, 2, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock_delta(&bv, 10, 1, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Children of 25" << std::endl;
    r = cds::fwdblock_delta(&bv, 25, 1, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Children of 35" << std::endl;
    r = cds::fwdblock_delta(&bv, 35, 2, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock_delta(&bv, 35, 1, -1, 50);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 45" << std::endl;
    r = cds::bwdblock(&bv, 45, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 40" << std::endl;
    r = cds::bwdblock(&bv, 40, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 35" << std::endl;
    r = cds::bwdblock(&bv, 35, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 30" << std::endl;
    r = cds::bwdblock(&bv, 30, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 25" << std::endl;
    r = cds::bwdblock(&bv, 25, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 20" << std::endl;
    r = cds::bwdblock(&bv, 20, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 15" << std::endl;
    r = cds::bwdblock(&bv, 15, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 10" << std::endl;
    r = cds::bwdblock(&bv, 10, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "BWD of 5" << std::endl;
    r = cds::bwdblock(&bv, 5, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    cds::rmM_tree_lite m_rm_m_tree(&bv, 4);
    m_rm_m_tree.print();

    std::cout << m_rm_m_tree.fwdsearch(5, -1, 3) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(5, -1, 2) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(5, -1, 1) << std::endl;

    std::cout << m_rm_m_tree.fwdsearch(10, -1, 2) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(10, -1, 1) << std::endl;

    std::cout << m_rm_m_tree.fwdsearch(25, -1, 1) << std::endl;

    std::cout << m_rm_m_tree.fwdsearch(35, -1, 2) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(35, -1, 1) << std::endl;


    std::cout << "BWD" << std::endl;
    bool next = true;
    std::cout << "BWD 45" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(45, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 40" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(40, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 35" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(35, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 30" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(30, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 25" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(25, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 20" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(20, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 15" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(15, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 10" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(10, 0, next) <<  " lastbit=" << next << std::endl;
    std::cout << "BWD 5" << std::endl;
    std::cout << m_rm_m_tree.bwdsearch(5, 0, next) <<  " lastbit=" << next << std::endl;

    return 0;
}
