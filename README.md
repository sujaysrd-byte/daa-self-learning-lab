# DAA self-learning lab

C++ programs for the Design and Analysis of Algorithms self-learning topics.

| File | Topic | Compared with |
|---|---|---|
| `strassen.cpp` | Strassen's matrix multiplication | Conventional multiplication |
| `combinatorial.cpp` | Permutations, combinations, subsets | Lexicographic permutations |
| `topological_sort.cpp` | Topological sorting by DFS | Kahn's algorithm |
| `skip_list.cpp` | Skip list insert, search, delete | `std::set` |
| `boyer_moore.cpp` | Boyer-Moore pattern matching | Brute force |
| `tsp_branch_bound.cpp` | Travelling salesperson, branch and bound | Exhaustive search |

`lab_utils.h` holds the shared test and timing helpers.

## Run

```
g++ -std=c++14 -O2 strassen.cpp -o strassen
./strassen test     # test cases
./strassen trace    # dry run
./strassen perf     # running times
./strassen          # keyboard input
```
