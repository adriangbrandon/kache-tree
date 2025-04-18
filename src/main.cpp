#include <iostream>
#include <rmM_tree_algorithm.hpp>
#include <rmM_tree.hpp>

int main() {

    sdsl::bit_vector bv(45, 0);
    bv[1] = 1; bv[2]=1; bv[4]=1; bv[7] = 1; bv[8] = 1;
    bv[10] = 1; bv[13] = 1; bv[14] = 1; bv[15] = 1;
    bv[17] = 1; bv[18] = 1; bv[19] = 1; bv[23] = 1;
    bv[25] = 1; bv[26] = 1; bv[28] = 1; bv[32] = 1;
    bv[34] = 1; bv[35] = 1, bv[36] = 1; bv[40] = 1;
    bv[41] = 1; bv[44] = 1;

    std::cout << "Children of 0" << std::endl;
    auto r = cds::fwdblock(bv, 0, 1, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock(bv, 0, 2, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock(bv, 0, 3, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Children of 5" << std::endl;
    r = cds::fwdblock(bv, 5, 1, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock(bv, 5, 2, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Children of 20" << std::endl;
    r = cds::fwdblock(bv, 20, 1, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Children of 30" << std::endl;
    r = cds::fwdblock(bv, 30, 1, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;
    r = cds::fwdblock(bv, 30, 2, -1, 45);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Parent of 40" << std::endl;
    r = cds::bwdblock(bv, 40, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Parent of 35" << std::endl;
    r = cds::bwdblock(bv, 35, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Parent of 30" << std::endl;
    r = cds::bwdblock(bv, 30, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Parent of 25" << std::endl;
    r = cds::bwdblock(bv, 25, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    std::cout << "Parent of 20" << std::endl;
    r = cds::bwdblock(bv, 20, 0, 0);
    std::cout << "d=" << r.d << " j=" << r.j << std::endl;

    cds::rmM_tree m_rm_m_tree(&bv, 4);
    m_rm_m_tree.print();

    std::cout << m_rm_m_tree.fwdsearch(0, -1, 3) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(0, -1, 2) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(0, -1, 1) << std::endl;

    std::cout << m_rm_m_tree.fwdsearch(5, -1, 2) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(5, -1, 1) << std::endl;

    std::cout << m_rm_m_tree.fwdsearch(20, -1, 1) << std::endl;

    std::cout << m_rm_m_tree.fwdsearch(30, -1, 2) << std::endl;
    std::cout << m_rm_m_tree.fwdsearch(30, -1, 1) << std::endl;
    return 0;
}
