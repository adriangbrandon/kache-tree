//
// Created by adrian on 8/5/25.
//


#include <iostream>
#include <vector>
#include <file.hpp>
#include <k2_tree.hpp>


typedef std::vector<std::vector<int64_t>> adj_list_type;


int main(int argc, char **argv) {


        if (argc < 4) {
            std::cerr << "Usage: " << argv[0] << " <pairs dir> <matrices dir> <logside>" << std::endl;
            exit(1);
        }

        std::string pairs_dir = argv[1];
        std::string matrices_dir = argv[2];
        uint logside = atoi(argv[3]);

        auto files = util::file::read_directory(pairs_dir);
        util::file::create_directory(matrices_dir);
        for(auto & file : files) {
            std::vector<uint32_t> coords;
            std::string file_path = pairs_dir + "/" + file;
            std::cout << "[" << file_path << "]" << std::endl;
            util::file::read_from_file(file_path, coords);
            cds::k2_tree<> k2tree(coords, (1 << logside),  100);
            sdsl::store_to_file(k2tree, matrices_dir + "/" + util::file::remove_extension(file) + ".kache");
        }
        return 0;
}