# C++ Thread Pool

A clean, modern C++17 thread pool implementation using `std::thread`, `std::mutex`, `std::condition_variable`.

## Why this project?
Shows multi-threading and task scheduling skills — very useful when working with multi-core Arm processors (Cortex-A, Neoverse) in mobile, embedded, automotive, or server software.

## Features
- Fixed-size worker threads (defaults to hardware_concurrency)
- Thread-safe task submission (lambdas, functions, any callable + arguments)
- `wait()` method to synchronize (wait until everything is done)
- Clean shutdown in destructor

## Build & Run (macOS / clang++)

```bash
mkdir build && cd build
cmake ..
make
./thread_pool_demo