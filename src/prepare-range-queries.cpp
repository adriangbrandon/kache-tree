//
// Created by fari on 2026/5/26.
//



/* What does this program generates?
 * Given a source directory containing files with pairs from adjacency-matrices.
 * Given height of the tree (19)
 * Given the number of nodes (325557) of the square matrix of [0.. nnodes] x [0..nnodes]
 * Given a number of queries nqueries (1000)
 * Given a window-width for the range queries (1, 10, 100, 10000,...)
 * We generate a set of nqueries random-window queries for each  matrix in the source directory
 * Those sets are saved into an output directory (ej. D1/RANGEQUERIES-W100), where two files are created:
 *    - a .query file containing lines with each query patterns of the format:    row1 row2 col1 col2  #nresults-num-points-in-window
 *    - a .query.res file where each line has all the points for the corresponding line in the .query file.
 *          i.e. it has the format:   nresults#  (x1,y1) (x2,y2) ...
 */

/*run as :
mkdir -p D1
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D1 D1/RANGEQUERIES-W100        19      325557      1000          100      | tee -a gen-ranges-cnr-2000.100.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D1 D1/RANGEQUERIES-W1000       19      325557      1000          1000     | tee -a gen-ranges-cnr-2000.1000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D1 D1/RANGEQUERIES-W10000      19      325557      1000          10000    | tee -a gen-ranges-cnr-2000.10000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D1 D1/RANGEQUERIES-W100000     19      325557      1000          100000   | tee -a gen-ranges-cnr-2000.100000.log


mkdir -p D2
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D2 D2/RANGEQUERIES-W100        23      6625370     1000          100      | tee -a gen-ranges-enwiki-2000.100.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D2 D2/RANGEQUERIES-W1000       23      6625370     1000          1000     | tee -a gen-ranges-enwiki-2000.1000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D2 D2/RANGEQUERIES-W10000      23      6625370     1000          10000    | tee -a gen-ranges-enwiki-2000.10000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D2 D2/RANGEQUERIES-W100000     23      6625370     1000          100000   | tee -a gen-ranges-enwiki-2000.100000.log


mkdir -p D3
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D3 D3/RANGEQUERIES-W100        20      862664      1000          100      | tee -a gen-ranges-eu-2000.100.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D3 D3/RANGEQUERIES-W1000       20      862664      1000          1000     | tee -a gen-ranges-eu-2000.1000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D3 D3/RANGEQUERIES-W10000      20      862664      1000          10000    | tee -a gen-ranges-eu-2000.10000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D3 D3/RANGEQUERIES-W100000     20      862664      1000          100000   | tee -a gen-ranges-eu-2000.100000.log


mkdir -p D4
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D4 D4/RANGEQUERIES-W100        23      4769354     1000          100      | tee -a gen-ranges-uk-2000.100.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D4 D4/RANGEQUERIES-W1000       23      4769354     1000          1000     | tee -a gen-ranges-uk-2000.1000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D4 D4/RANGEQUERIES-W10000      23      4769354     1000          10000    | tee -a gen-ranges-uk-2000.10000.log
 ./dfs-kdtree/build/prepare-range-queries ./wikipedia/pairs/D4 D4/RANGEQUERIES-W100000     23      4769354     1000          100000   | tee -a gen-ranges-uk-2000.100000.log
*/



#include <iostream>
#include <vector>
#include <file.hpp>
#include <k2_tree.hpp>

#include <chrono>
#define NANO_TO_MILLI 1000000.0

////////////////////////////////////
#define OUTPOINTS_TO_FILE 0  // MUST BE SET TO 1 if RUNTEST ==1 --> SO THAT file .query.res is populated with points in window
#define RUNTESTS 0           //if set to 1: builds kache-tree and runs all range-queries to test if results are correct
////////////////////////////////////

#define VERBOSE 0          //writes additional info.
#define VERBOSETESTS 0     //if 1: shows the results of each range-query run




typedef std::vector<std::vector<int64_t>> adj_list_type;

namespace rangeGenerator {
    /******* Generates Random Window Queries and saves them *****************/
    class writer {

    public:

        /*counts number of points in window [ (r1,c1) .. (r2,c2) ]
         */
        static uint64_t countMatches( const std::vector<std::vector<int64_t>> &adjM, const int32_t maxrc, const int32_t width,
                        int32_t r1, int32_t r2, int32_t c1, int32_t c2) {
            uint64_t nresults = 0;
            //counts number of points in window [ (r1,c1) .. (r2,c2) ]
            for (auto i = r1; i<=r2; ++i ) {
                if (!adjM[i].empty()) {
                    for (auto j = 0; j  < adjM[i].size(); j++) {
                        if (adjM[i][j]>=c1 && adjM[i][j] <=c2) {
                            nresults++;
                        }
                    }
                }
            }
            return nresults;
        }

        /*****************************************************************************************************************/
        /* Checks if window [ (r1,c1) .. (r2,c2) ] contains any point.
         * If true, then nothing else is done, and r1,r2, c1, c2 are not modified.
         * Else we still consider rows [r1..r2].
         *      We check if rows [r1..r2] contain points.
         *          In that case, randomly chooses one of them and centers the columns of the window on it (updating only c1,c2)
         *          Otherwise, the window is discarded (returning 0 = npoints)
         */
        /*this leads to dense windows in general*/
        /* in en-wiki, for width >10000 few calls to adjustPonts where done ==> sparse windows
         * however,    for width <=1000 many calls to adjustPoints where done ==> Denser windows.
         * Indeed, typically the sum of points was typically higher with windows of width=1000 than for width =10000,
         * That is why we proposed also adjustPoints defined below */
        static uint64_t adjustPointsUNIF( const std::vector<std::vector<int64_t>> &adjM, const int32_t maxrc, const int32_t width,
                        int32_t r1, int32_t r2, int32_t &c1, int32_t &c2) {
            uint64_t nresults = 0;

            //counts number of points in window [ (r1,c1) .. (r2,c2) ]
            nresults = countMatches( adjM, maxrc, width, r1, r2, c1, c2 );
            if (nresults) return nresults; //if there are points in the window, then window is not modified

            //there are no points in the current window ==> adjust if possible.
            //counts number of points in rows: r1<=i <=r2
            uint64_t npoints = 0;
            for (auto i = r1; i<=r2; ++i ) {
                if (!adjM[i].empty()) {
                    npoints += adjM[i].size();
                }
            }

            if (npoints) {
                //Since there are npoints in rows [r1..r2], then we choose one randomly
                int64_t x,y=0;
                int64_t pospoint=0;
                int64_t currpoint=0;
                if (npoints>1)
                    pospoint= rand() % (npoints-1);


                for (auto i = r1; i<=r2; ++i ) {
                    if (!adjM[i].empty()) {
                        for (auto j = 0; j  < adjM[i].size(); j++) {
                            x=i; y=adjM[i][j];
                            currpoint ++;
                            if (currpoint >pospoint) break;
                        }
                    }
                    if (currpoint >pospoint) break;
                }
                //the random point chosen is (i, M[i],[j]) ... bu
                if (y-width/2 <=0 ) y=0;
                else y-= width/2;

                if (y+width >= maxrc) y=maxrc-1-width;

                c1=y;
                c2=y+ width-1;

                //counts number of points in window [ (r1,c1) .. (r2,c2) ]
                return countMatches( adjM, maxrc, width, r1, r2, c1, c2 );
            }
        return 0;
        }

       /*****************************************************************************************************************/
        /* Checks if window [ (r1,c1) .. (r2,c2) ] contains any point.
         * If true, then nothing else is done, and r1,r2, c1, c2 are not modified.
         * Else we still consider rows [r1..r2].
         *      We check if rows [r1..r2] contain points.
         *          In that case,we move the window to the right (c1+k*width)%maxrc columns (k>=1).
         *              Until it has any points!
         *          Otherwise, the window is discarded (returning 0 = npoints)
         */
        /*this leads to sparse windows in general*/
        static uint64_t adjustPoints( const std::vector<std::vector<int64_t>> &adjM, const int32_t maxrc, const int32_t width,
                        int32_t r1, int32_t r2, int32_t &c1, int32_t &c2) {
            uint64_t nresults = 0;

            //counts number of points in window [ (r1,c1) .. (r2,c2) ]
            nresults = countMatches( adjM, maxrc, width, r1, r2, c1, c2 );
            if (nresults) return nresults; //if there are points in the window, then window is not modified

            //there are no points in the current window ==> adjust if possible.
            //counts number of points in rows: r1<=i <=r2
            uint64_t npoints = 0;
            for (auto i = r1; i<=r2; ++i ) {
                if (!adjM[i].empty()) {
                    npoints += adjM[i].size();
                }
            }

            if (npoints) {
                //Since there are npoints in rows [r1..r2], then we look for matches to the right (mod maxrc)

                uint64_t step = width, newcount=0;
                while (newcount==0) {
                    if (c1+width-1>=maxrc) {
                        c2=maxrc;
                        c1=maxrc-(width-1);
                        newcount = countMatches( adjM, maxrc, width, r1, r2, c1, c1+width-1 );
                        if (newcount) break;
                        c1=0;
                    }
                    else {
                        newcount = countMatches( adjM, maxrc, width, r1, r2, c1, c1+width-1 );
                        if (newcount) break;
                        c1 +=step;
                    }
                }
                c2=c1+width-1;

                //counts number of points in window [ (r1,c1) .. (r2,c2) ]
                return countMatches( adjM, maxrc, width, r1, r2, c1, c2 );
            }
        return 0;
        }


        /* Gets points in window and writes them into output stream*/
        static void outPoints( std::ofstream &output, const std::vector<std::vector<int64_t>> &adjM,
                        int32_t r1, int32_t r2, int32_t c1, int32_t c2, uint64_t nresults) {
            output    << nresults << "# ";
            //std::cout << nresults << "# ";
            for (auto i=r1; i<=r2; ++i ) {
                if (!adjM[i].empty()) {
                    for (auto j = 0; j < adjM[i].size(); j++) {
                        if (adjM[i][j]>=c1 && adjM[i][j] <=c2) {
                            output    << "("<<i<<","<<adjM[i][j]<<")" << " ";
                           // std::cout << "("<<i<<","<<adjM[i][j]<<")" << " ";
                        }
                    }
                }
            }
            output    << std::endl;
            //std::cout << std::endl;
        }

        /* Creates nqueries non-empty window regions and saves them into .query (range) and .query.res (points in window)*/
        static void generate_rand_window(const std::string &file_queries, const int32_t maxrc, const int32_t nqueries,
                                                const int32_t width, const std::vector<uint32_t> &coords){
            std::ofstream output_query(file_queries+ ".query");  //concatenar .query  y a otro fichero .log

            std::ofstream output_results(file_queries+ ".query.res");  //concatenar .query  y a otro fichero .log

            // M: Matrix regarded as a vector of vectors -> For all j=0.. M[i].size()-1, M[i][j] = x indicates that celd (i,x) is active.
            std::vector<std::vector<int64_t>> M(maxrc+1);

            int64_t maxr=-1,minr=999999999999L,maxc=-1,minc=999999999999L; //Simply show the values read from coords
            for (size_t i = 0; i + 1 < coords.size(); i += 2) {
                M[coords[i]].push_back({coords[i + 1]});
                if (coords[i] < minr) minr=coords[i];
                if (coords[i] > maxr) maxr=coords[i];
                if (coords[i+1] < minc) minc=coords[i+1];
                if (coords[i+1] > maxc) maxc=coords[i+1];
            }
            uint64_t tres=0;

            std::cout << "minr=" << minr << " maxr=" << maxr << " minc=" << minc << " maxc=" << maxc << " read from source adj-list of Matrix"<< std::endl;

            //srand (time(NULL));
            //srand (myseed);


            maxr=-1;minr=999999999999L;maxc=-1;minc=999999999999L;

            for(int64_t i = 0; i < nqueries; ++i){
                int32_t r1 = rand() % (maxrc-width-1);
                int32_t c1 = rand() % (maxrc-width-1);
                int32_t r2 = r1 + width-1;
                int32_t c2 = c1 + width-1;

                uint64_t nres;
                //nres= countMatches( M, maxrc, width, r1, r2, c1, c2 );
                //output_query << "####" <<r1 << " " << r2 << " " << c1 << " " << c2 << " #" << nres << std::endl;
                nres= adjustPoints( M, maxrc, width, r1, r2, c1, c2 );  //if needed

                if (nres) {  // if there are points in the (adjusted) window ...
                    tres +=nres;
                    //Appends query window to .query file
                    output_query << r1 << " " << r2 << " " << c1 << " " << c2 << " #" << nres << std::endl;
                    //Appends points to .query.res file
                    #if OUTPOINTS_TO_FILE ==1
                    outPoints( output_results, M, r1, r2, c1, c2, nres );
                    #endif
                    if (r1 < minr) minr=r1;
                    if (r2 > maxr) maxr=r2;
                    if (c1 < minc) minc=c1;
                    if (c2 > maxc) maxc=c2;
                }
                else {
                    //this query is discarded as it returned no points ==> will create a new one in next loop
                    --i;
                }
            }
            std::cout << "On all generated windows: minr=" << minr << " maxr=" << maxr << " minc=" << minc << " maxc=" << maxc << " read from source adj-list of Matrix"<< std::endl;



            output_query.close();
            output_results.close();
            std::cout << "*" << nqueries <<"* Window queries (width="<<width<<") generated for matrix '" << file_queries <<
                                           "':: Avg-points=" << tres/nqueries << "."<< std::endl;
        }

    };



   class reader {

    public:

       /* Gets coordinates of window and number of expected results*/
       static bool readNextWindow(std::ifstream &input, uint32_t &r1, uint32_t &r2, uint32_t &c1, uint32_t &c2, uint & nresults) {
            std::string line;
            if (std::getline(input, line)) {
                std::stringstream ss(line);
                char sep1; //#
                //line format:    r1 r2 c1 c2 #nresults
                ss >> r1 >> r2 >> c1 >> c2 >> sep1 >> nresults;
                return true;
            }
            return false;
        }

        /* Creates nqueries non-empty window regions and saves them into .query (range) and .query.res (points in window)*/
        static void read_window_queries(const std::string &file_queries,
                                    std::vector<std::vector<uint32_t>> &queries){
            std::ifstream input_query(file_queries+ ".query");  //concatenar .query  y a otro fichero .log

            std::vector<std::vector<uint32_t>> Q;
            uint32_t r1, r2, c1, c2, nresults;
            uint64_t tres=0;

            while ( readNextWindow(input_query, r1, r2, c1, c2, nresults) ) {
                std::vector<uint32_t> window;
                window.push_back(r1);window.push_back(r2);window.push_back(c1);window.push_back(c2);window.push_back(nresults);
                tres += nresults;
                Q.push_back(window);   //r1, r2, c1, c2, nresults
            }
            input_query.close();
            queries = Q;

            uint32_t nqueries = Q.size();
            std::cout << "\t *" << nqueries <<"* Window queries Read from '" << file_queries+ ".query" << "':: Avg-points=" << tres/nqueries << "."<< std::endl;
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

       /* Creates nqueries non-empty window regions and saves them into .query (range) and .query.res (points in window)*/
       static void read_window_queries_PointSets(const std::string &file_queries,  std::vector<std::vector<std::pair<uint32_t, uint32_t>>> &pointSets){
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
                std::cout << "\t *" << nqueries <<"* Window queries Read from '" << file_queries+ ".query.res" << "':: Avg-points=" << tres/nqueries << "."<< std::endl;
        }

       static void print_window_query_points(std::vector<std::vector<std::pair<uint32_t, uint32_t>>> &pointSets, uint32_t i) {
           std::cout << "["<<pointSets[i].size() << "]:: " ;
           for (uint64_t j=0; j < pointSets[i].size(); j++) {
               std::cout << "(" << pointSets[i][j].first << "," << pointSets[i][j].second  << ")" << " ";
           }
           std::cout << std::endl;
       }

   };


}


int main(int argc, char **argv) {

        if (argc < 7) {
            std::cerr << "Usage: " << argv[0] << " <pairs dir> <output-queries[&matrices] dir> <logside>  <<nnodes>>  <<nqueries>> ><width>> " << std::endl;
            exit(1);
        }

        std::string pairs_dir = argv[1];
        std::string matrices_dir = argv[2];
        uint logside = atoi(argv[3]);
        uint b = 1000 ;  //for kache-tree construction
        uint32_t nnodes = atoi(argv[4]);
        uint32_t nqueries = atoi(argv[5]);
        uint32_t width = atoi(argv[6]);

        ulong myseed = time(NULL);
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

            rangeGenerator::writer::generate_rand_window(matrices_dir + "/" + util::file::remove_extension(file) ,
                                                   nnodes,nqueries,width, coords);

            //Read queries generated
            std::vector<std::vector<uint32_t>> queries;
            rangeGenerator::reader::read_window_queries(matrices_dir +  "/" + util::file::remove_extension(file), queries);

            std::vector<std::vector<std::pair<uint32_t, uint32_t>>> pointSets;
            rangeGenerator::reader::read_window_queries_PointSets(matrices_dir + "/" + util::file::remove_extension(file), pointSets);

            uint64_t i=0;
            #if VERBOSE == 1
            //show the points generated for each query
            for (auto & query : queries) {
                std::cout << "Query: " << query[0] << " " << query[1] << " " << query[2] << " " << query[3] << " #nresults:" << query[4] << std::endl;
                rangeGenerator::reader::print_window_query_points (pointSets, i++);
            }
            #endif

        #if RUNTESTS == 1
            cds::k2_tree<> k2tree(coords, (1 << logside),  b);
            sdsl::store_to_file(k2tree, matrices_dir +  "/" + util::file::remove_extension(file) + ".kache");

            //run all the range-queries over the k2-tree
            uint32_t nqueries = queries.size();
            uint64_t nresults = 0;
            auto t1 =  std::chrono::high_resolution_clock::now();
            for (i=0; i<nqueries; ++i) {
                uint64_t nresultsExp = queries[i][4];
                //std::cout << "Query: " << query[0] << " " << query[1] << " " << query[2] << " " << query[3] << " #nresults:" << query[4] << std::endl;
                //rangeGenerator::reader::print_window_query_points (pointSets, i++);

                std::vector<std::pair<uint32_t, uint32_t>> rr;
                k2tree.rec_range (rr, 5, k2tree.dimensions, queries[i][0], queries[i][1], queries[i][2], queries[i][3],0, 0 );
                nresults += rr.size();
                #if VERBOSETESTS ==1
                std::cout << "\t Q"<<i+1<<": Range numb Points Recovered is: " << rr.size() << ", expected = " << nresultsExp << std::endl;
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
                        std::cout << "\t \t Error: Query-line: " << queries[i][0] << " " << queries[i][1] << " " << queries[i][2] << " "
                                                            << queries[i][3]<< " #nresults:" <<queries[i][4] << std::endl;
                        std::cout << "\t \t Error: " << rr.size() << " points recovered, expected " << pointSets[i].size() << std::endl;
                        std::cout << "\t \t Error: expected point is (" << pointSets[i][j].first << ","<< pointSets[i][j].second <<")"
                                            << " recovered point is (" << rr[j].first << ","<< rr[j].second <<") !!!" << std::endl;
                        exit(1);
                    }
                    else {
                        #if VERBOSETESTS ==1
                        std::cout << "\t \t Check OK: points in range-window match expected points " << std::endl;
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
            std::cout << "\t TEST: done. [ range-queries ] - "<<nqueries <<" TESTs SUCCEEDED - !" << std::endl;

                        total_results_all +=nresults;

        #endif
        }

        #if RUNTESTS == 1
        std::cout << "\t **total results overall:  "<<total_results_all  << "**" << std::endl;
        #endif
        return 0;
}