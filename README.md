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

Use CMake 3.20 or newer, a C++20 compiler and standard library, and Python 3.9+
for the integration tests. Python needs no third-party packages.
Each standalone program has its own executable. The six sorting functions
link into one test executable.

### Ubuntu

```sh
sudo apt install build-essential python3 cmake libboost-dev libcurl4-openssl-dev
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

Install Desktop development with C++ and vcpkg. In PowerShell, set
`VCPKG_ROOT` to your vcpkg directory. CMake uses [vcpkg.json](vcpkg.json)
to install Boost.Asio and libcurl during configuration.

```powershell
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
.\build\Release\barriers.exe
```

For a smaller local build on either platform, omit the vcpkg toolchain
and configure a fresh build directory with `-DBUILD_THREAD_POOL=OFF`
and `-DBUILD_DOWNLOADER=OFF`.

## What the tests check

[GitHub Actions](.github/workflows/ci.yml) builds all examples on Ubuntu
and Windows on pushes and pull requests. CTest runs 33 tests per platform.
Each test has a timeout. No external server is required during testing.

- Six sorting algorithms match `std::sort` on 136 inputs each, including
  empty ranges, duplicates, integer limits and seeded random data.
- The barrier and latch examples finish with 512 bags. The race example
  must match the order of the operations it reports.
- The thread pool processes IDs 0 through 99 exactly once. Other checks
  cover work distribution, semaphore capacity, futures and queue totals.
- Parallel sums, merge sort and matrix multiplication are checked against
  known results. The matrix test uses a small rectangular input.
- Two processes exchange a message through shared memory. A local HTTP
  server tests download sizes, request counts and handling of HTTP 404.
- Design pattern tests check the expected sequence of output messages.

When adding a standalone example, register it with `example()` in
[CMakeLists.txt](CMakeLists.txt) and add a behaviour check to
[check_example.py](tests/check_example.py). Files named `pattern_*.cpp`
are registered automatically.

## Running other examples

- Start `shared_memory` in one terminal. When it prints the waiting message,
  start a second copy in another terminal. Both exit after one exchange.
- `race_condition` uses a mutex but leaves the order of additions and doublings open.
- `download_images` sends requests to a third-party HTTP server.
  Its availability is outside this project’s control.
- Review input sizes before running the benchmarks. Some allocate large arrays.
