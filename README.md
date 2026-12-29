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

## Build and test

Use CMake 3.20 or newer and a C++20 compiler and standard library.
Each standalone program has its own executable. The six sorting functions
link into one test executable.

### Ubuntu

```sh
sudo apt install build-essential cmake libboost-dev libcurl4-openssl-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

To build and run just the barrier example after configuration:

```sh
cmake --build build --target barriers
./build/barriers
```

### Windows (Visual Studio)

With the Desktop development with C++ workload installed, run in PowerShell:

```powershell
cmake -S . -B build -DBUILD_THREAD_POOL=OFF -DBUILD_DOWNLOADER=OFF
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
.\build\Release\barriers.exe
```

The two switches work on either platform. They skip the Boost.Asio thread
pool and the libcurl downloader respectively. Both are enabled by default.

## What the tests check

- Six sorting algorithms match `std::sort` on 136 inputs each, including
  empty ranges, duplicates, integer limits and seeded random data.
- The barrier and latch examples each finish with 512 bags. Five additions
  of three to the initial one must finish before five doublings.
- With Boost enabled, the thread pool must print each task ID from 0 to 99
  exactly once. Worker order can vary.

GitHub Actions builds the full set on Ubuntu and the dependency-free
subset on Windows. The tests run offline.

## Running other examples

- Start `shared_memory` in one terminal. When it prints the waiting message,
  start a second copy in another terminal. Both exit after one exchange.
- `race_condition` deliberately demonstrates unsynchronised access.
- `download_images` sends requests to a third-party HTTP server.
  Its availability is outside this project’s control.
- Review input sizes before running the benchmarks. Some allocate large arrays.
