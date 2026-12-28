// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by adrian on 8/5/25.
//


#include <iostream>
#include <iomanip>
#include <vector>
#include <file.hpp>
#include <kache_tree.hpp>


typedef std::vector<std::vector<int64_t>> adj_list_type;


int main(int argc, char **argv) {


        if (argc < 5) {
            std::cerr << "Usage: " << argv[0] << " <pairs dir> <matrices dir> <logside> <b>" << std::endl;
            exit(1);
        }

        std::string pairs_dir = argv[1];
        std::string matrices_dir = argv[2];
        uint32_t logside = atoi(argv[3]);
        uint32_t b = atoi(argv[4]);

		uint64_t totalbytes=0;
		uint64_t nfiles=0;
        auto files = util::file::read_directory(pairs_dir);
        util::file::create_directory(matrices_dir + "-" + std::to_string(b));
        for(auto & file : files) {
            std::vector<uint32_t> coords;
            std::string file_path = pairs_dir + "/" + file;
           // std::cout << "[" << file_path << "]" << std::endl;
            util::file::read_from_file(file_path, coords);
            cds::kache_tree<> kache(coords, (1 << logside),  b);
            sdsl::store_to_file(kache, matrices_dir + "-" + std::to_string(b) + "/" + util::file::remove_extension(file) + ".kache");
            
            uint64_t aux = sdsl::size_in_bytes(kache);
			std::cout << "[" << file_path << "] bytes: " << aux << std::endl;
			totalbytes += aux;
			nfiles ++;
        }
        
        	std::cout << "[AVG SIZE OF MATRICES] bytes: " <<  std::fixed << std::setprecision(0) << 1.0*totalbytes /nfiles << "  ::nmatrices = " << nfiles <<  std::defaultfloat << std::endl;
        return 0;
}
