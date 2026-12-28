# Kache-tree: Cache-Oblivious Compressed Boolean Matrices

A compact, cache-friendly representation of sparse boolean matrices (graphs, binary relations) in C++11.
The matrix is stored as a quadtree laid out in depth-first order, and the operations work directly on that
representation, without decompressing it.

| Operation | Call |
|---|---|
| Boolean product | `cds::op::mult(C, A, B)` |
| Union / intersection | `cds::op::sum(C, A, B)` / `cds::op::op_and(C, A, B)` |
| Transitive closure | `cds::op::clos(C, A, true)` |
| Matrix-vector product | `cds::op::mult_vec(y, A, x)` |

## Build

Requires CMake ≥ 3.10, a C++11 compiler and [sdsl-lite](https://github.com/simongog/sdsl-lite):

```bash
git clone https://github.com/simongog/sdsl-lite.git && cd sdsl-lite && ./install.sh   # installs in $HOME
```

Then, in this repository (add `-DSDSL_ROOT=<prefix>` if sdsl is not in your home directory):

```bash
cmake -B build
cmake --build build -j4
(cd build && ctest)
```

## Try it

```bash
./build/multiply                          # product of two small matrices
./build/graph examples/data/graph.txt     # your graph: one "source target" pair per line
./scripts/run-mult.sh                     # small space/time benchmark on synthetic data
```

## Use it in your code

```cpp
#include <kache_tree.hpp>
#include <kache_tree_operations.hpp>

std::vector<std::vector<int64_t>> rows_a = {{1, 3}, {2}, {}, {0}};  // columns with a one, per row
std::vector<std::vector<int64_t>> rows_b = {{0}, {2}, {3}, {1, 2}};

cds::kache_tree<> A(rows_a, 512), B(rows_b, 512), C;                // 512: block size
cds::op::mult(C, A, B);
for (auto &p : C.get_points()) { /* p.first = row, p.second = column */ }
sdsl::store_to_file(C, "c.kache");                                  // sdsl::load_from_file to read it
```

```cmake
add_subdirectory(kache-tree)
target_link_libraries(my_program PRIVATE kache)
```

Both operands must have the same dimensions. A larger block size uses less space but navigates more slowly.

## Choosing the rmM-tree

Navigation relies on an rmM-tree. There are two layouts:

| `KACHE_RMM` | Class | Layout |
|---|---|---|
| `co` (default) | `cds::rmM_tree_lite_co` | cache-oblivious |
| `lite` | `cds::rmM_tree_lite` | level-order |

To switch all the programs, build in another directory:

```bash
cmake -B build-lite -DKACHE_RMM=lite && cmake --build build-lite -j4
BUILD=build-lite OUT=exp-lite ./scripts/run-mult.sh
```

In your code, `cds::kache_tree<>` is the default one and `cds::kache_tree<cds::rmM_tree_lite>` the other.
The `.kache` files of one version cannot be loaded with the other: build them again.

## Files

- `.pairs`: binary, consecutive `uint32_t` row, column (0-based). Create it with `text2pairs`.
- `.kache`: a serialized Kache-tree. `build-kache-tree <pairs_dir> <out> <logside> <b>` converts a directory
  of `.pairs` with coordinates below 2^logside into `<out>-<b>/`.

## Layout

- `include/`, `lib/`: the library
- `examples/`, `tests/`: start here
- `src/tools/`: generators and format converters
- `src/experiments/`: benchmarks (`exp-*`) and PageRank. `*-alternateDirs` take the operands from two directories
- `src/dev/`: old manual tests (`-DKACHE_BUILD_DEV=ON`)

## Authors

- Antonio Fariña
- Adrián Gómez-Brandón
- Asunción Gómez-Colomer
- Gonzalo Navarro

## License

GNU General Public License v3.0 or later, see [LICENSE](LICENSE).

Copyright (C) 2026 the authors. Uses [sdsl-lite](https://github.com/simongog/sdsl-lite) (GPLv3).
