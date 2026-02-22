#include "thread_pool.hpp"
#include <chrono>
#include <iostream>
#include <numeric>
#include <vector>
#include <cmath>

void compute_heavy(int task_id, double& output) {
    double sum = 0.0;
    constexpr int iterations = 80'000'000;
    for (int i = 0; i < iterations; ++i) {
        sum += std::sin(static_cast<double>(i + task_id) * 0.0001);
    }
    output = sum;
}

int main() {
    std::cout << "=== C++ Thread Pool Demo ===\n";
    std::cout << "Hardware threads available: " << std::thread::hardware_concurrency() << "\n\n";

    ThreadPool pool;

    pool.submit([] { std::cout << "Simple task 1 running\n"; });
    pool.submit([] { std::cout << "Simple task 2 running\n"; });

    constexpr size_t num_tasks = 16;
    std::vector<double> results(num_tasks, 0.0);

    auto start = std::chrono::high_resolution_clock::now();

    for (size_t i = 0; i < num_tasks; ++i) {
        pool.submit(compute_heavy, static_cast<int>(i), std::ref(results[i]));
    }

    pool.wait();

    auto end = std::chrono::high_resolution_clock::now();
    double elapsed = std::chrono::duration<double>(end - start).count();

    double total = std::accumulate(results.begin(), results.end(), 0.0);
    std::cout << "Parallel execution time: " << elapsed << " seconds\n";
    std::cout << "Total result (sanity check): " << total << "\n";

    std::cout << "\nAll tasks completed.\n";
    return 0;
}