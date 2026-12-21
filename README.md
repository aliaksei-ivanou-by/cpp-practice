# C++ Practice

Standalone C++ examples covering concurrency, parallel algorithms, sorting and design patterns.

## Contents

| Topic | Files |
| --- | --- |
| Threads and synchronisation | `Barriers.cpp`, `Conditional variables.cpp`, `Future.cpp`, `Latch.cpp`, `Producer-Consumer.cpp`, `Race Condition.cpp`, `Semaphore.cpp`, `Thread Pool.cpp` |
| Parallel algorithms and measurements | `Divide and Conquer.cpp`, `Matrix Multiply.cpp`, `Measure Speedup.cpp`, `Merge Sort.cpp` |
| Networking and interprocess communication | `Download images.cpp`, `mapping_between_processes.cpp` |
| Design patterns | `pattern_*.cpp` |
| Sorting | `sort_*.cpp` |

## Building examples

Build one program at a time. Some files are helper implementations without an entry point and need a separate driver. The repository has no combined build target.

The barrier, latch and semaphore examples require C++20. For example, with a GCC toolchain that provides the required standard-library facilities:

```sh
g++ -std=c++20 -pthread Barriers.cpp -o barriers
./barriers
```

`Thread Pool.cpp` uses Boost.Asio; `Download images.cpp` uses libcurl. These examples need the corresponding development packages and compiler/linker settings. Shared-memory code contains platform-specific branches and must be checked for the target operating system.

These are practice examples, including deliberate race-condition demonstrations. Successful compilation of one file does not establish correctness or portability of the rest.
