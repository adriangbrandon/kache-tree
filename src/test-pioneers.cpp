//
// Created by adrian on 22/5/25.
//


#include <sdsl/bit_vectors.hpp>
#include <pioneers.hpp>

int main() {

    cds::bitmap bv(75);
    for (uint64_t i = 0; i < bv.size(); i++) {
        bv[i] = 0;
    }
    bv[1] = 1; bv[2] = 1;
    bv[6] = 1; bv[8] = 1; bv[9] = 1;
    bv[11] = 1; bv[12] = 1; bv[14] = 1;
    bv[15] = 1; bv[16] = 1;
    bv[20] = 1; bv[21] = 1;
    bv[25] = 1; bv[26] = 1;
    bv[31] = 1; bv[33] = 1; bv[34] = 1;
    bv[35] = 1; bv[36] = 1;
    bv[40] = 1; bv[41] = 1;
    bv[45] = 1; bv[46] = 1;
    bv[51] = 1; bv[52] = 1; bv[53] = 1; bv[54] = 1;
    bv[55] = 1; bv[56] = 1;
    bv[60] = 1; bv[61] = 1;
    bv[65] = 1; bv[66] = 1;
    bv[70] = 1; bv[71] = 1;

    cds::pioneers<> pios(&bv, 2);
    pios.print();

    auto r = pios.fwdsearch(5, 3); //c=3, t=1 = 3
    std::cout << r << std::endl;
    r = pios.fwdsearch(5, -1, 2); //c=3, t=2 = 2
    std::cout << r << std::endl;
    r = pios.fwdsearch(5, -1, 1); //c=3, t=3 = 1
    std::cout << r << std::endl;
    r = pios.fwdsearch(10, -1, 3); //c=3, t=1 = 3
    std::cout << r << std::endl;
    r = pios.fwdsearch(10, -1, 2); //c=3, t=2 = 2
    std::cout << r << std::endl;
    r = pios.fwdsearch(10, -1, 1); //c=3, t=3 = 1
    std::cout << r << std::endl;
    r = pios.fwdsearch(30, -1, 3); //c=3, t=1 = 3
    std::cout << r << std::endl;
    r = pios.fwdsearch(30, -1, 2); //c=3, t=2 = 2
    std::cout << r << std::endl;
    r = pios.fwdsearch(30, -1, 1); //c=3, t=3 = 1
    std::cout << r << std::endl;

    r = pios.fwdsearch(50, -1, 4); //c=4, t=1 = 4
    std::cout << r << std::endl;
    r = pios.fwdsearch(50, -1, 3); //c=4, t=2 = 3
    std::cout << r << std::endl;
    r = pios.fwdsearch(50, -1, 2); //c=4, t=3 = 2
    std::cout << r << std::endl;
    r = pios.fwdsearch(50, -1, 1); //c=4, t=4 = 1
    std::cout << r << std::endl;

    auto r2 = pios.fwdsearch(5, -1, 0);
    std::cout << r2 << std::endl;
}
