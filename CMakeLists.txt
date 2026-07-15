cmake_minimum_required(VERSION 2.8.7)
#cmake_minimum_required(VERSION 3.6)
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMakeModules")
include(AppendCompilerFlags)
set(CMAKE_OSX_ARCHITECTURES x86_64)

project(Kdtree-DFUDS)
set(CMAKE_PROJECT_NAME "Kdtree-DFUDS")

#Change to "Debug" when you need it
set(CMAKE_BUILD_TYPE "Debug")

# C++11 compiler Check
if(NOT CMAKE_CXX_COMPILER_VERSION) # work around for cmake versions smaller than 2.8.10
    execute_process(COMMAND ${CMAKE_CXX_COMPILER} -dumpversion OUTPUT_VARIABLE CMAKE_CXX_COMPILER_VERSION)
endif()
if(CMAKE_CXX_COMPILER MATCHES ".*clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_COMPILER_IS_CLANGXX 1)
endif()
if( (CMAKE_COMPILER_IS_GNUCXX AND ${CMAKE_CXX_COMPILER_VERSION} VERSION_LESS 4.7) OR
(CMAKE_COMPILER_IS_CLANGXX AND ${CMAKE_CXX_COMPILER_VERSION} VERSION_LESS 3.2))
    message(FATAL_ERROR "Your C++ compiler does not support C++11. Please install g++ 4.7 (or greater) or clang 3.2 (or greater)")
else()
    message(STATUS "Compiler is recent enough to support C++11.")
endif()
if( CMAKE_COMPILER_IS_GNUCXX )
    append_cxx_compiler_flags("-fpermissive -std=c++11 -Wall -Wextra " "GCC" CMAKE_CXX_FLAGS)
    append_cxx_compiler_flags("-msse4.2 -O3 -ffast-math -funroll-loops -fno-omit-frame-pointer -g" "GCC" CMAKE_CXX_FLAGS_RELEASE)
else()
    append_cxx_compiler_flags("-fpermissive -std=c++11" "CLANG" CMAKE_CXX_FLAGS)
    append_cxx_compiler_flags("-stdlib=libc++" "CLANG" CMAKE_CXX_FLAGS)
    append_cxx_compiler_flags("-msse4.2 -O3  -ffast-math -funroll-loops -DNDEBUG" "CLANG" CMAKE_CXX_FLAGS_RELEASE)
endif()
include(CheckSSE)
FindSSE ()
if( SSE4_2_FOUND )
    if( CMAKE_COMPILER_IS_GNUCXX )
        append_cxx_compiler_flags("-msse4.2" "GCC" CMAKE_CXX_FLAGS)
    else()
        append_cxx_compiler_flags("-msse4.2" "CLANG" CMAKE_CXX_FLAGS)
    endif()
    message(STATUS "CPU does support SSE4.2.")
else()
    message(STATUS "CPU does NOT support SSE4.2")
endif()

set(srcs #lib/rmM_tree_algorithm.cpp
         lib/rmM_tree_algorithm_lite.cpp
         # include/rmM_tree_algorithm.hpp
         #include/k2_tree_operations.hpp
)

include_directories(~/include
        ${CMAKE_HOME_DIRECTORY}/include
        ${CMAKE_HOME_DIRECTORY}/nfa/include)

add_subdirectory(nfa)

link_directories(~/lib)

#BENCH EXECUTABLES
add_executable(main ${srcs} src/main.cpp)
target_link_libraries(main sdsl divsufsort divsufsort64)

add_executable(test-bv ${srcs} src/test-bv.cpp)
target_link_libraries(test-bv sdsl divsufsort divsufsort64)


add_executable(test-k2tree ${srcs} src/test-k2tree.cpp)
target_link_libraries(test-k2tree sdsl divsufsort divsufsort64)

add_executable(test-sum ${srcs} src/test-sum.cpp)
target_link_libraries(test-sum sdsl divsufsort divsufsort64)

add_executable(test-mult ${srcs} src/test-mult.cpp)
target_link_libraries(test-mult sdsl divsufsort divsufsort64)

add_executable(test-operations ${srcs} src/test-operations.cpp)
target_link_libraries(test-operations sdsl divsufsort divsufsort64)

add_executable(build-k2tree ${srcs} src/build-k2tree.cpp)
target_link_libraries(build-k2tree sdsl divsufsort divsufsort64)

add_executable(build-k2tree-pio-rrr ${srcs} src/build-k2tree-pio-rrr.cpp)
target_link_libraries(build-k2tree-pio-rrr sdsl divsufsort divsufsort64)

add_executable(build-k2tree-pio-sd ${srcs} src/build-k2tree-pio-sd.cpp)
target_link_libraries(build-k2tree-pio-sd sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree ${srcs} src/exp-mult-k2tree.cpp)
target_link_libraries(exp-mult-k2tree sdsl divsufsort divsufsort64)

add_executable(exp-sum-k2tree ${srcs} src/exp-sum-k2tree.cpp)
target_link_libraries(exp-sum-k2tree sdsl divsufsort divsufsort64)

add_executable(read_pairs ${srcs} src/read_pairs.cpp)
target_link_libraries(read_pairs sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree-D ${srcs} src/exp-mult-k2tree-D.cpp)
target_link_libraries(exp-mult-k2tree-D sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree-D-v2 ${srcs} src/exp-mult-k2tree-D-v2.cpp)
target_link_libraries(exp-mult-k2tree-D-v2 sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree-D-v3 ${srcs} src/exp-mult-k2tree-D-v3.cpp)
target_link_libraries(exp-mult-k2tree-D-v3 sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree-D-v4 ${srcs} src/exp-mult-k2tree-D-v4.cpp)
target_link_libraries(exp-mult-k2tree-D-v4 sdsl divsufsort divsufsort64)

add_executable(exp-mult-vec-k2tree-D ${srcs} src/exp-mult-vec-k2tree-D.cpp)
target_link_libraries(exp-mult-vec-k2tree-D sdsl divsufsort divsufsort64)

add_executable(exp-clos-k2tree-D-v4 ${srcs} src/exp-clos-k2tree-D-v4.cpp)
target_link_libraries(exp-clos-k2tree-D-v4 sdsl divsufsort divsufsort64)

add_executable(exp-clos-k2tree-D-v4-ntimes ${srcs} src/exp-clos-k2tree-D-v4-ntimes.cpp)
target_link_libraries(exp-clos-k2tree-D-v4-ntimes sdsl divsufsort divsufsort64)

add_executable(exp-clos-slow-k2tree-D-v4-ntimes ${srcs} src/exp-clos-slow-k2tree-D-v4-ntimes.cpp)
target_link_libraries(exp-clos-slow-k2tree-D-v4-ntimes sdsl divsufsort divsufsort64)

add_executable(exp-and-k2tree-D ${srcs} src/exp-and-k2tree-D.cpp)
target_link_libraries(exp-and-k2tree-D sdsl divsufsort divsufsort64)

add_executable(exp-sum-k2tree-D ${srcs} src/exp-sum-k2tree-D.cpp)
target_link_libraries(exp-sum-k2tree-D sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree-D-pio-rrr ${srcs} src/exp-mult-k2tree-D-pio-rrr.cpp)
target_link_libraries(exp-mult-k2tree-D-pio-rrr sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree-D-pio-sd ${srcs} src/exp-mult-k2tree-D-pio-sd.cpp)
target_link_libraries(exp-mult-k2tree-D-pio-sd sdsl divsufsort divsufsort64)



add_executable(generate src/generate.cpp)

add_executable(test-pioneers ${srcs} src/test-pioneers.cpp)
target_link_libraries(test-pioneers sdsl divsufsort divsufsort64)

add_executable(test-range ${srcs} src/test-range.cpp)
target_link_libraries(test-range sdsl divsufsort divsufsort64)

add_executable(prepare-range-queries ${srcs} src/prepare-range-queries.cpp)
target_link_libraries(prepare-range-queries sdsl divsufsort divsufsort64)

add_executable(exp-range-queries ${srcs} src/exp-range-queries.cpp)
target_link_libraries(exp-range-queries sdsl divsufsort divsufsort64)

add_executable(prepare-range-row-queries ${srcs} src/prepare-range-row-queries.cpp)
target_link_libraries(prepare-range-row-queries sdsl divsufsort divsufsort64)

add_executable(exp-range-row-queries ${srcs} src/exp-range-row-queries.cpp)
target_link_libraries(exp-range-row-queries sdsl divsufsort divsufsort64)

add_executable(exp-mult-k2tree-D-v4-alternateDirs ${srcs} src/exp-mult-k2tree-D-v4-alternateDirs.cpp)
target_link_libraries(exp-mult-k2tree-D-v4-alternateDirs sdsl divsufsort divsufsort64)

add_executable(exp-sum-k2tree-D-alternateDirs ${srcs} src/exp-sum-k2tree-D-alternateDirs.cpp)
target_link_libraries(exp-sum-k2tree-D-alternateDirs sdsl divsufsort divsufsort64)

add_executable(exp-and-k2tree-D-alternateDirs ${srcs} src/exp-and-k2tree-D-alternateDirs.cpp)
target_link_libraries(exp-and-k2tree-D-alternateDirs sdsl divsufsort divsufsort64)

add_executable(generate-synthetic ${srcs} src/generate-synthetic.cpp)
target_link_libraries(generate-synthetic sdsl divsufsort divsufsort64)

add_executable(generate-syntheticN ${srcs} src/generate-syntheticN.cpp)
target_link_libraries(generate-syntheticN sdsl divsufsort divsufsort64)

add_executable(transpose ${srcs} src/transpose.cpp)
target_link_libraries(transpose sdsl divsufsort divsufsort64)

add_executable(pagerank ${srcs} src/pagerank.cpp)
target_link_libraries(pagerank sdsl divsufsort divsufsort64)

add_executable(webgraph2pair src/webgraph2pair.cpp)
add_executable(webgraph2edf src/webgraph2edf.cpp)
add_executable(pairs2edf src/pairs2edf.cpp)

add_executable(clos-matrices ${srcs} src/synthetic/clos_matrices.cpp)
target_link_libraries(clos-matrices sdsl divsufsort divsufsort64)

add_executable(kache-query ${srcs} src/kache-query.cpp)
target_link_libraries(kache-query sdsl divsufsort divsufsort64 nfa)
