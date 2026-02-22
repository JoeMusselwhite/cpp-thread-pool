cmake_minimum_required(VERSION 3.15)
project(CppThreadPool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(thread_pool_demo
    src/main.cpp
)

target_include_directories(thread_pool_demo PRIVATE include)

# Good practice: warnings + optimization
target_compile_options(thread_pool_demo PRIVATE -Wall -Wextra -Wpedantic -O2)