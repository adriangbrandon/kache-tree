// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Adrián Gómez Brandón and contributors

//
// Created by fari on 2026/5/26.
//



/* What does this program generates?
 * Given a source directory containing files with pairs from adjacency-matrices.
 * Given height of the tree (19)
 * Given the number of nodes (325557) of the square matrix of [0.. nnodes] x [0..nnodes]
 * Given a number of queries nqueries (1000)
 * We generate a set of nqueries random row-queries for each  matrix in the source directory
 * Those sets are saved into an output directory (ej. D1/ROWQUERIES), where two files are created:
 *    - a .query file containing lines with each query patterns of the format:    row1  #nresults-num-points-in-row
 *    - a .query.res file where each line has all the points for the corresponding line in the .query file.
 *          i.e. it has the format:   nresults#  (x1,y1) (x2,y2) ...
 */

/*run as :
mkdir -p D1
 ./prepare-range-row-queries ./wikipedia/pairs/D1 D1/ROWQUERIES    19      325557      1000        | tee -a gen-ranges-cnr-2000.100.log

mkdir -p D2
 ./prepare-range-row-queries ./wikipedia/pairs/D2 D2/ROWQUERIES    23      6625370     1000        | tee -a gen-ranges-enwiki-2000.100.log

mkdir -p D3
 ./prepare-range-row-queries ./wikipedia/pairs/D3 D3/ROWQUERIES    20      862664      1000        | tee -a gen-ranges-eu-2000.100.log

mkdir -p D4
 ./prepare-range-row-queries ./wikipedia/pairs/D4 D4/ROWQUERIES    23      4769354     1000        | tee -a gen-ranges-uk-2000.100.log
*/



#include <iostream>
#include <vector>
#include <file.hpp>
#include <kache_tree.hpp>

#include <chrono>
#define NANO_TO_MILLI 1000000.0

////////////////////////////////////
#define OUTPOINTS_TO_FILE 0  // MUST BE SET TO 1 if RUNTEST ==1 --> SO THAT file .query.res is populated with points in window
#define RUNTESTS 0           //if set to 1: builds kache-tree and runs all ROW-queries to test if results are correct
////////////////////////////////////

#define VERBOSE 0          //writes additional info.
#define VERBOSETESTS 0     //if 1: shows the results of each ROW-query run




typedef std::vector<std::vector<int64_t>> adj_list_type;

namespace rangeRowGenerator {
    /******* Generates Random Window Queries and saves them *****************/
    class writer {
    public:

        /* Gets points in window and writes them into output stream*/
        static void outPoints( std::ofstream &output, const std::vector<std::vector<int64_t>> &adjM,
                        int32_t row, uint64_t nresults) {
            output  << nresults << "# ";
            uint32_t i = row;
            for (auto j = 0; j < adjM[i].size(); j++) {
                output  << "("<<i<<","<<adjM[i][j]<<")" << " ";
            }
            output  << std::endl;
        }

        /* Creates nqueries non-empty ROW queries and saves them into .query (row) and .query.res (result points in row query)*/
        static void generate_row_query(const std::string &file_queries, const int32_t maxrc, const int32_t nqueries,
                                                 const std::vector<uint32_t> &coords){
            std::ofstream output_query(file_queries+ ".query");  //concatenar .query  y a otro fichero .log
            std::ofstream output_results(file_queries+ ".query.res");  //concatenar .query  y a otro fichero .log

            // M: Matrix regarded as a vector of vectors -> For all j=0.. M[i].size()-1, M[i][j] = x indicates that celd (i,x) is active.
            std::vector<std::vector<int64_t>> M(maxrc+1);

            for (size_t i = 0; i + 1 < coords.size(); i += 2) {
                M[coords[i]].push_back({coords[i + 1]});
            }
            uint64_t tres=0;

            std::vector<uint32_t> usedrows;
            for (auto i=0;i<M.size();++i) {
                if (!M[i].empty()) {
                    usedrows.push_back(i);
                }
            }

            for(auto i=0; i < nqueries; ++i){
                int32_t pos = rand() % usedrows.size();
                int32_t row = usedrows[pos];
                uint64_t nres = M[row].size();

                tres +=nres;
                //Appends query window to .query file
                output_query << row <<  " #" << nres << std::endl;
                //Appends points to .query.res file
#if OUTPOINTS_TO_FILE ==1
                outPoints( output_results, M, row, nres );
#endif
            }

            output_query.close();
            output_results.close();
            std::cout << "*" << nqueries <<"* Window-Row queries generated for matrix '" << file_queries <<
                                           "':: Avg-points=" << tres/nqueries << "."<< std::endl;
        }
    };



   class reader {

    public:

       /* Gets coordinates of window and number of expected results*/
       static bool readNextPattern(std::ifstream &input, uint32_t &row, uint32_t & nresults) {
            std::string line;
            if (std::getline(input, line)) {
                std::stringstream ss(line);
                char sep1; //#
                //line format:   rowVal #nresults
                ss >> row >> sep1 >> nresults;
                return true;
            }
            return false;
        }

        /* Creates nqueries non-empty window regions and saves them into .query (range) and .query.res (points in window)*/
        static void read_row_queries(const std::string &file_queries,
                                    std::vector<std::vector<uint32_t>> &queries){
            std::ifstream input_query(file_queries+ ".query");  //concatenar .query  y a otro fichero .log

            std::vector<std::vector<uint32_t>> Q;
            uint32_t row, nresults;
            uint64_t tres=0;

            while ( readNextPattern(input_query, row,  nresults) ) {
                std::vector<uint32_t> pat;
                pat.push_back(row);pat.push_back(nresults);
                tres += nresults;
                Q.push_back(pat);   //row, nresults
            }
            input_query.close();
            queries = Q;

            uint32_t nqueries = Q.size();
            std::cout << "\t *" << nqueries <<"* Row queries Read from '" << file_queries+ ".query" << "':: Avg-points=" << tres/nqueries << "."<< std::endl;
        }


       /* Reads a line including "nresults" points, and recovers those points*/
       static std::vector<std::pair<uint32_t, uint32_t>> readNextWindowPoints(std::ifstream &input) {
           std::vector<std::pair<uint32_t, uint32_t>> points;
           uint64_t nresults;
           std::string line;

           if (std::getline(input, line)) {
               std::stringstream ss(line);
               //line format:   nresults # (r1,c1) (r2,c2) ...
               char sep1;
               ss >> nresults >> sep1;
               for (auto i=0; i<nresults; ++i ) {
                   uint32_t r,c;
                   char sepL,sepR,sepC; //  (r1,c1) (r2,c2) ...
                   ss >> sepL>> r >>sepC >> c >> sepR;
                   //points.push_back(r);
                   //points.push_back(c);
                   points.emplace_back(r, c);
               }
           }
           return points;
       }

       /* Creates nqueries non-empty row queries and saves them into .query (row) and .query.res (points in query results)*/
       static void read_row_queries_PointSets(const std::string &file_queries,  std::vector<std::vector<std::pair<uint32_t, uint32_t>>> &pointSets){
            std::ifstream input_results(file_queries+ ".query.res");  //concatenar .query  y a otro fichero .log

            std::vector<std::vector<std::pair<uint32_t, uint32_t>>> QPS;
            uint64_t tres=0;
            std::vector<std::pair<uint32_t, uint32_t>> points = readNextWindowPoints(input_results);
            while ( ! points.empty() ) {
                tres += points.size();
                QPS.push_back(points);   //x, y, x, y ...
                points = readNextWindowPoints(input_results);
            }
            input_results.close();
            pointSets = QPS;

            uint32_t nqueries = QPS.size();
           if (nqueries)
                std::cout << "\t *" << nqueries <<"* Row queries Read from '" << file_queries+ ".query.res" << "':: Avg-points=" << tres/nqueries << "."<< std::endl;
        }

       static void print_row_query_points(std::vector<std::vector<std::pair<uint32_t, uint32_t>>> &pointSets, uint32_t i) {
           std::cout << "["<<pointSets[i].size() << "]:: " ;
           for (uint64_t j=0; j < pointSets[i].size(); j++) {
               std::cout << "(" << pointSets[i][j].first << "," << pointSets[i][j].second  << ")" << " ";
           }
           std::cout << std::endl;
       }

   };


}


int main(int argc, char **argv) {

        if (argc < 6) {
            std::cerr << "Usage: " << argv[0] << " <pairs dir> <output-queries[&matrices] dir> <logside>  <<nnodes>>  <<nqueries>>  " << std::endl;
            exit(1);
        }

        std::string pairs_dir = argv[1];
        std::string matrices_dir = argv[2];
        uint32_t logside = atoi(argv[3]);
        uint32_t b = 1000 ;  //for kache-tree construction
        uint32_t nnodes = atoi(argv[4]);
        uint32_t nqueries = atoi(argv[5]);
       // uint32_t width = atoi(argv[6]);

        uint64_t myseed = time(NULL);
        //srand (time(NULL));
        srand (myseed);
        std::cout << "Seed chosen: " << myseed << std::endl;


        uint64_t total_results_all =0;
        auto files = util::file::read_directory(pairs_dir);
        util::file::create_directory(matrices_dir) ;
        for(auto & file : files) {
            std::vector<uint32_t> coords;
            std::string file_path = pairs_dir + "/" + file;
            std::cout << "[" << file_path << "]" << std::endl;
            util::file::read_from_file(file_path, coords);

            rangeRowGenerator::writer::generate_row_query(matrices_dir + "/" + util::file::remove_extension(file) ,
                                                   nnodes,nqueries, coords);

            //Read queries generated
            std::vector<std::vector<uint32_t>> queries;
            rangeRowGenerator::reader::read_row_queries(matrices_dir +  "/" + util::file::remove_extension(file), queries);

            std::vector<std::vector<std::pair<uint32_t, uint32_t>>> pointSets;
            rangeRowGenerator::reader::read_row_queries_PointSets(matrices_dir + "/" + util::file::remove_extension(file), pointSets);

            uint64_t i=0;
            #if VERBOSE == 1
            //show the points generated for each query
            for (auto & query : queries) {
                std::cout << "Query: " << query[0] << " " << query[1] << " " << query[2] << " " << query[3] << " #nresults:" << query[4] << std::endl;
                rangeRowGenerator::reader::print_window_query_points (pointSets, i++);
            }
            #endif

        #if RUNTESTS == 1
            cds::kache_tree<> kache(coords, (1 << logside),  b);
            sdsl::store_to_file(kache, matrices_dir +  "/" + util::file::remove_extension(file) + ".kache");

            //run all the row over the kache-tree
            uint32_t nqueries = queries.size();
            uint64_t nresults = 0;
            auto t1 =  std::chrono::high_resolution_clock::now();
            for (i=0; i<nqueries; ++i) {
                uint64_t nresultsExp = queries[i][1];
                //std::cout << "Query: " << query[0] << " " << query[1] << " " << query[2] << " " << query[3] << " #nresults:" << query[4] << std::endl;
                //rangeRowGenerator::reader::print_window_query_points (pointSets, i++);

                std::vector<std::pair<uint32_t, uint32_t>> rr;
                kache.rec_range (rr, 5, kache.dimensions, queries[i][0], queries[i][0], 0, nnodes,0, 0 );
                nresults += rr.size();
                #if VERBOSETESTS ==1
                std::cout << "\t Q"<<i+1<<": Row Query numb Points Recovered is: " << rr.size() << ", expected = " << nresultsExp << std::endl;
                #endif

                //rr[0].second -=2;  // <-- provocar un fallo !
                //CHECKS IF RESULTS ARE EQUAL TO THE EXPECTED ONES.
                    // Sort by first, then by second element
                    std::sort(rr.begin(), rr.end());
                    //Compare results with expected Results
                    auto j = 0;
                    bool failed_check = false;
                    for (auto & p : rr) {
                        if (rr[j].first != pointSets[i][j].first || rr[j].second != pointSets[i][j].second) {failed_check = true;break;}
                        ++j;
                    }
                    if (failed_check) {
                        std::cout << "\t \t Error: Query-line: row is " << queries[i][0] << " #nresults:" <<queries[i][1] << std::endl;
                        std::cout << "\t \t Error: " << rr.size() << " points recovered, expected " << pointSets[i].size() << std::endl;
                        std::cout << "\t \t Error: expected point is (" << pointSets[i][j].first << ","<< pointSets[i][j].second <<")"
                                            << " recovered point is (" << rr[j].first << ","<< rr[j].second <<") !!!" << std::endl;
                        exit(1);
                    }
                    else {
                        #if VERBOSETESTS ==1
                        std::cout << "\t \t Check OK: points in row-query match expected points " << std::endl;
                        #endif
                    }

            }
            std::cout << "\t TEST: Nqueries run = " << nqueries << ". Total Points recoverd: " << nresults << ", avg pts/nqueries: " << (double)nresults / nqueries <<  std::endl;
            auto t2 =  std::chrono::high_resolution_clock::now();
            auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t2-t1).count();
            //std::cerr << space << ";" << ns / (double) ((nmatrices-1)*NANO_TO_MILLI) << std::endl;
            //std::cerr << "\t TEST: Total time: millisec: " << ns / (double) (NANO_TO_MILLI) << std::endl;
            std::cout << "\t TEST: Total time: millisec: " << ns / (double) (NANO_TO_MILLI) << std::endl;
            std::cout << "\t TEST: Avg   time: millisec: " << ns / (double) (NANO_TO_MILLI) / nqueries  << std::endl;
            std::cout << "\t TEST: done. [ row-queries ] - "<<nqueries <<" TESTs SUCCEEDED - !" << std::endl;

                        total_results_all +=nresults;

        #endif
        }

        #if RUNTESTS == 1
        std::cout << "\t **total results overall:  "<<total_results_all  << "**" << std::endl;
        #endif
        return 0;
}