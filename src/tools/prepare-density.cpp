// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 8/5/25.
//

//
// Created by adrian on 8/5/25.
//
#include <iostream>
#include <chrono>
#include <vector>
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>
#include <file.hpp>

#define NANO_TO_MILLI 1000000.0

typedef std::vector< std::pair<std::string, uint64_t> > file_list_type;
// pair < filename.pairs , number-of-points >


/* Creates outdir/subdir
 * Copies any file X from src_pairs_dir/X to outdir/subdir/X it is has a number of elements between
 * min_elems and max_elems.
 */
void write_pairs_out( file_list_type &m_files_list, std::string src_pairs_dir,
                      std::string outdir, std::string outsubdir,
                      uint64_t min_elems, uint64_t max_elems) {

    std::string dstdir = outdir +"/"+outsubdir;
    if (!util::file::file_exists(outdir)) util::file::create_directory(outdir);
    if (!util::file::file_exists(dstdir)) util::file::create_directory(dstdir);

    uint32_t i=0;
    std::cout << "To copy files from " << src_pairs_dir << " to " << dstdir << "... " << std::endl;
    std::cout << "   min_number_of points: " << min_elems << "; max_number_of_points: " << max_elems << "... " << std::endl;
    for(auto & pair : m_files_list) {
        if ((pair.second >=min_elems) && (pair.second <=max_elems)) {
            std::string filename = pair.first;
            std::vector<uint8_t> data;
            util::file::read_from_file(src_pairs_dir+"/"+filename, data);
            util::file::write_to_file(dstdir+"/"+filename, data);
            std::cout << "copied " << src_pairs_dir+"/"+filename << " to "<< dstdir+"/"+filename << "(" << pair.second <<" elements)"<< std::endl;
            i++;
        }
    }
    std::cout << "done (" << i << ") files copied !!" <<  std::endl;
}

// Comparator that compares two pairs'
// second members
auto compare_pairs = [](std::pair<std::string, uint64_t> a, std::pair<std::string, uint64_t> b) {
    return a.second > b.second;
};

int main(int argc, char **argv) {

    if (argc < 8) {
        std::cout << "Syntax: "<< argv[0] << " matrices_dir src_pairs_dir dst_pairs_dir out_subdir min_n, max_n <sorted|unsorted>" << std::endl;
        std::cout <<"\t matrices_dir: is a directory containing matrices-of a kache-tree" << std::endl;
        std::cout <<"\t src_pairs_dir: is a directory containing files of source pairs" << std::endl;
        std::cout <<"\t dst_pairs_dir: is the output directory (to copy source-pairs files into)" << std::endl;
        std::cout <<"\t dst_subdir: a new subdirectory created within dst_pairs_dir" << std::endl;
        std::cout <<"\t filters out source-pairs files containing [min_n, max_n] elements" << std::endl;
        std::cout <<"\t sort: if set to 'sorted', it sorts the files by number of elements decreasingly" << std::endl;
        std::cout <<"\t       otherwise, it keeps file_ordering from matrices_dir" << std::endl;
        exit(0);
    }
    std::string matrices_dir = argv[1];
    std::string src_pairs_dir = argv[2];
    std::string dst_pairs_dir = argv[3];
    std::string out_subdir = argv[4];
    uint64_t min_n = atol(argv[5]);
    uint64_t max_n = atol(argv[6]);
    std::string sorted =argv[7];

    std::cout << "We will copy files from " << src_pairs_dir << " to " << dst_pairs_dir <<"/"<<out_subdir<< "... " << std::endl;
    std::cout << "  if their number of points is within [" << min_n << "," << max_n << "]... " << std::endl;
    std::cout << "  To know the number-of-points we load the kache-trees from... " << matrices_dir<< std::endl;

    if (sorted.compare("sorted") ==0)
        std::cout << "  The generated files of pairs will be sorted by number of elements decreasingly" << std::endl;
    else std::cout <<"  The generated files of pairs will NOT be sorted by number of elements decreasingly" << std::endl;



    //Reads the files from the kds_kache directory and gathers the number of elements.
    auto files = util::file::read_directory(matrices_dir);
    std::sort(files.begin(), files.end());

    file_list_type m_files_list(files.size());
    std::cout << "Reading matrices..." << std::endl <<  std::flush;

    uint32_t nmatrices =0;
    auto t1 = std::chrono::high_resolution_clock::now();
    for(auto & file : files) {
        cds::kache_tree<> tmp;
        std::string file_path = matrices_dir + "/" + file;
        std::cout << "[" << file_path << "]" << ";";

        sdsl::load_from_file(tmp, file_path);
        m_files_list[nmatrices].first = util::file::remove_extension(file) + ".pairs";
        m_files_list[nmatrices].second = tmp.get_elems();

        std::cout << m_files_list[nmatrices].first << "; " << m_files_list[nmatrices].second <<  std::endl;
        nmatrices ++;
    }
    std::cout << " done. " << std::endl;
    auto t2 =  std::chrono::high_resolution_clock::now();

    //sort vector  by number of elements.
    if (sorted.compare("sorted") ==0) {
        std::sort(m_files_list.begin(), m_files_list.end(), compare_pairs);
        std::cout << "generated pair files are sorted by number of elements decreasingly" << std::endl;
    }

    //
    write_pairs_out(m_files_list,src_pairs_dir, dst_pairs_dir, out_subdir, min_n, max_n);

    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2-t1).count();
    std::cout << ns / (double) (NANO_TO_MILLI) << " millisecs."<< std::endl;


}
