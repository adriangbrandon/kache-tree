// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2018-2026 Adrián Gómez Brandón and contributors

//
// Created by Adrián on 31/12/20.
//

#ifndef UTILITIES_FILE_HPP
#define UTILITIES_FILE_HPP


#include <vector>
#include <iostream>
#include <fstream>
#include <cctype>
#include <sys/stat.h>
#include <dirent.h>
#include <stdint.h>


namespace util {


    namespace file {

        inline std::vector<std::string> read_directory(const std::string& name)
        {
            struct dirent **namelist;
            int n;
            std::vector<std::string> v;
            n = scandir(name.c_str(), &namelist, 0, alphasort);
            if (n > 0){
                while (n--) {
                    if(namelist[n]->d_type == DT_REG ||  namelist[n]->d_type == DT_LNK){
                        v.push_back(namelist[n]->d_name);
                    }
                    free(namelist[n]);
                }
                free(namelist);
            }
            return v;
        }

        inline bool create_directory(const std::string& name){
            int status;
            status = mkdir(name.c_str(), S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
            return (status == 0);
        }

        inline uint64_t file_size(const std::string& file){
            struct stat fs;
            if(stat(file.c_str(), &fs) != 0) {
                return 0;
            };
            return fs.st_size;
        }

        inline bool file_exists(const std::string &file){
            struct stat fs;
            return (stat(file.c_str(), &fs) == 0);
        }

        inline std::string remove_extension(const std::string &file){
            auto pos_last_slash = file.find_last_of("\\/");
            auto pos_last_point = file.find_last_of('.');
            if(pos_last_point != -1 && (pos_last_slash == -1 || pos_last_slash < pos_last_point)){
                return file.substr(0, pos_last_point);
            }
            return file;
        }

        template<class t_value>
        void write_to_file(const std::string& file, const std::vector<t_value> &container){
            std::ofstream out(file, std::ios::out | std::ios::binary );
            out.write((char*) &container[0], container.size() * sizeof(t_value));
        }

        template<class t_value>
        void read_from_file(const std::string& file, std::vector<t_value> &container){
            std::ifstream in(file, std::ios::in | std::ios::binary );
            uint64_t size = file_size(file);
            container.resize(size / sizeof(t_value));
            in.read((char*) &container[0], container.size() * sizeof(t_value));
        }
    }



}



#endif //UTILITIES_FILE_HPP
