//
// Created by adrian on 8/5/25.
//


#include <iostream>
#include <vector>
#include <file.hpp>
#include <k2_tree.hpp>


typedef std::vector<std::vector<int64_t>> adj_list_type;


int main(int argc, char **argv) {


        if (argc < 5) {
            std::cerr << "Usage: " << argv[0] << " <pairs dir> <matrices dir> <logside> <b>" << std::endl;
            exit(1);
        }

        std::string pairs_dir = argv[1];
        std::string matrices_dir = argv[2];
        uint logside = atoi(argv[3]);
        uint b = atoi(argv[4]);

        auto files = util::file::read_directory(pairs_dir);
        util::file::create_directory(matrices_dir + "-" + std::to_string(b));
        for(auto & file : files) {
            std::vector<uint32_t> coords;
            std::string file_path = pairs_dir + "/" + file;
            std::cout << "[" << file_path << "]" << std::endl;
            util::file::read_from_file(file_path, coords);
            cds::k2_tree_pioneers_sd_type k2tree(coords, (1 << logside),  b);
            sdsl::store_to_file(k2tree, matrices_dir + "-" + std::to_string(b) + "/" + util::file::remove_extension(file) + ".kache-pio-sd");
        }
        return 0;
}