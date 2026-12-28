// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//generate-syntheticN 1000 100000 outdir 20

//
// Created by adrian on 2/5/25.
//


#include <vector>
#include <cstdint>
#include <random>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>
#include <file.hpp>



std::pair<uint32_t, uint32_t> random_point(uint32_t size){
    uint32_t y = rand() % size+1;
    uint32_t x = rand() % size+1;
    return {x, y};
}


// Comparator that compares two pairs'
// second members
auto compare_pairs = [](std::pair<uint32_t , uint32_t> a, std::pair<uint32_t , uint32_t> b) {
    return a.second < b.second;
};

void generate_matrix(uint32_t size, uint64_t m, std::string out_dir,std::string filename) {
    std::set<std::pair<uint32_t, uint32_t>> points;

    while(points.size() < m) {
        std::pair<uint32_t, uint32_t> p;
        p=random_point(size);
        points.insert(p);
    } //sorted by 1st coordinate

    std::vector<uint32_t> data;
    for (auto pair : points) {
        data.push_back(pair.first);
        data.push_back(pair.second);
    }

    std::cout << "Points generated: " ;
    for (auto i=0;i<4;i++) {
        std::cout << "(" << data[i*2] << ", " << data[i*2+1] << ")" ;
    }
    std::cout << " ... " ;
    for (auto i=m-4;i<m;i++) {
        std::cout << "(" << data[i*2] << ", " << data[i*2+1] << ")" ;
    }
    std::cout << std::endl;

    std::string outpath=out_dir + "/" + filename;
    util::file::write_to_file(outpath, data);
    std::cout << "["<< outpath <<"]::" << data.size()/2 << " points written (sorted by y)" << std::endl;

    /*
    // Print the pairs present in the set
    std::vector<uint32_t> data2;
    util::file::read_from_file(out_dir + "/" + filename, data2);
    uint64_t m2;
    std::cout << std::endl;
    for (m2 = 0; m2 < data2.size(); m2 += 2) {
        std::cout << "Pair read " << (m2+2)/2 << "(" << data2[m2] << ", " << data2[m2+1] << ")" << std::endl;
    }
     */

}

int main(int argc, char **argv){
    if (argc !=5) {
        std::cout << "Usage: " << argv[0] << " <side-size> <N> <out-dir> <iters>" << std::endl;
        std::cout << "\t ex:" << argv[0] << " 1000 10000 out-dir 5" << std::endl;
        std::cout << std::endl;
        std::cout << "\t This will generate N random points (x,y) for a 1000x1000 matrix M" << std::endl;
        std::cout << "\t    save them (in order (y,x) into out-dir/uniform.<side-size>.<N>.k.pairs" << std::endl;
        std::cout << "\t    Recall N is the number of non-empty cells in M" << std::endl;
        std::cout << "\t    Recall also both x and y \in [1..1000]" << std::endl;
        std::cout << "\t    Note: k \in [1..<iters>]" << std::endl;
        std::cout << std::endl;
        return 0;
    }


    uint32_t size = atoi(argv[1]);     //matrix side.
    uint64_t m = atol(argv[2]);  //number of non-empty cells in the matrix.
    std::string out_dir = argv[3];
    uint32_t iters = atoi(argv[4]);

    double density = (double) m / ((double)(size * size));  //density

    std::cout << "Generating << iters << matrices with: "<< std::endl;
    std::cout << "\t side size  :" << size << std::endl;
    std::cout << "\t num-points :" << m << " --> density: " << density << std::endl;
    std::cout << "\t (x,y) in   :" << "( [1.."<<size<<"] x [1.."<<size<<"] " << std::endl;
    std::cout << std::endl;

    for (auto i = 1; i <= iters; ++i) {
        std::ostringstream filename;
        filename << "uniform_" <<"size." << size <<"_m." <<m << "." << i <<".pairs";
        generate_matrix(size, m, out_dir, filename.str());
    }


    return 0;
}








/*
//
// Created by adrian on 2/5/25.
//


#include <vector>
#include <cstdint>
#include <random>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>
#include <file.hpp>



std::pair<uint32_t, uint32_t> random_point(uint32_t size){
    uint32_t y = rand() % size+1;
    uint32_t x = rand() % size+1;
    return {x, y};
}


// Comparator that compares two pairs'
// second members
auto compare_pairs = [](std::pair<uint32_t , uint32_t> a, std::pair<uint32_t , uint32_t> b) {
    return a.second < b.second;
};

void generate_matrix(uint32_t size, uint64_t m, std::string out_dir,std::string filename) {
    std::set<std::pair<uint32_t, uint32_t>> point_set;

    while(point_set.size() < m) {
        std::pair<uint32_t, uint32_t> p;
        p=random_point(size);
        point_set.insert(p);
    }

    //vector to sort the points by the second coordinate
    std::vector<std::pair<uint32_t, uint32_t>> points;
    for (auto pair : point_set) {
        points.push_back(pair);
    }
    std::sort(points.begin(), points.end(),compare_pairs);

    std::vector<uint32_t> data;
    for (auto pair : points) {
        data.push_back(pair.second);
        data.push_back(pair.first);
    }

    std::cout << "Points generated:" << std::endl;
    uint32_t i=1;
    for (auto pair : points) {
        if ((i<5) ||(i>m-5)) {
            std::cout << "Pair " << i << ": ";
            std::cout << "(" << pair.first << ", " << pair.second << ")" << std::endl;
        }
        if ( !((i<5) ||(i>m-5)) && (i>m-7))
            std::cout << " ... " << std::endl;
        i++;
    }

    std::string outpath=out_dir + "/" + filename;
    util::file::write_to_file(outpath, data);
    std::cout << "["<< outpath <<"]::" << data.size()/2 << " points written (sorted by y)" << std::endl;
    // Print the pairs present in the set


  //  std::vector<uint32_t> data2;
  //  util::file::read_from_file(out_dir + "/" + filename, data2);
  //  uint64_t m2;
  //  std::cout << std::endl;
  //  for (m2 = 0; m2 < data2.size(); m2 += 2) {
  //      std::cout << "Pair read " << (m2+2)/2 << "(" << data2[m2] << ", " << data2[m2+1] << ")" << std::endl;
  //  }

}

int main(int argc, char **argv){
    if (argc !=5) {
        std::cout << "Usage: " << argv[0] << " <side-size> <density> <out-dir> <iters>" << std::endl;
        std::cout << "\t ex:" << argv[0] << " 1000 0.01 out-dir 5" << std::endl;
        std::cout << std::endl;
        std::cout << "\t This will generate N random points (x,y) for a 1000x1000 matrix M" << std::endl;
        std::cout << "\t    save them (in order (y,x) into out-dir/uniform.<side-size>.<N>.k.pairs" << std::endl;
        std::cout << "\t    Recall N = 1000 * 1000 * 0.01  (i.e. number of non-empty points in M" << std::endl;
        std::cout << "\t    Recall also both x and y \in [1..1000]" << std::endl;
        std::cout << "\t    Note: k \in [1..<iters>]" << std::endl;
        std::cout << std::endl;
        return 0;
    }



    uint32_t size = atoi(argv[1]);     //matrix side.
    double_t density = atof(argv[2]);  //density.
    std::string out_dir = argv[3];
    uint32_t iters = atoi(argv[4]);

    uint64_t m = size * size * density; //number-of-points set in matrix

    std::cout << "Generating << iters << matrices with: "<< std::endl;
    std::cout << "\t side size  :" << size << std::endl;
    std::cout << "\t num-points :" << m << " --> density: " << density << std::endl;
    std::cout << "\t (x,y) in   :" << "( [1.."<<size<<"] x [1.."<<size<<"] " << std::endl;
    std::cout << std::endl;

    for (auto i = 1; i < iters; ++i) {
        std::ostringstream filename;
        filename << "uniform_" <<"size." << size <<"_m." <<m << "." << i <<".pairs";
        generate_matrix(size, m, out_dir, filename.str());
    }


    return 0;
}




*/