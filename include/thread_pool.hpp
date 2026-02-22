#ifndef THREAD_POOL_HPP
#define THREAD_POOL_HPP

#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <atomic>
#include <stdexcept>
#include <tuple>
#include <utility>

class ThreadPool {
public:
    explicit ThreadPool(size_t num_threads = std::thread::hardware_concurrency())
        : stop(false), busy_count(0) {
        if (num_threads == 0) {
            num_threads = std::thread::hardware_concurrency();
        }
        workers.reserve(num_threads);
        for (size_t i = 0; i < num_threads; ++i) {
            workers.emplace_back(&ThreadPool::worker, this);
        }
    }

    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all();

        for (auto& t : workers) {
            if (t.joinable()) {
                t.join();
            }
        }
    }

    // Submit any callable + arguments (header-only template)
    template <typename F, typename... Args>
    void submit(F&& f, Args&&... args) {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            if (stop) {
                throw std::runtime_error("Cannot submit task to stopped thread pool");
            }
            tasks.emplace([f = std::forward<F>(f),
                           args = std::make_tuple(std::forward<Args>(args)...)]() mutable {
                std::apply(f, args);
            });
        }
        condition.notify_one();
    }

    void wait() {
        std::unique_lock<std::mutex> lock(wait_mutex);
        wait_cv.wait(lock, [this] {
            std::lock_guard<std::mutex> qlock(queue_mutex);
            return busy_count == 0 && tasks.empty();
        });
    }

private:
    void worker() {
        while (true) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(queue_mutex);
                condition.wait(lock, [this] { return stop || !tasks.empty(); });
                if (stop && tasks.empty()) {
                    return;
                }
                task = std::move(tasks.front());
                tasks.pop();
            }

            ++busy_count;
            task();
            --busy_count;

            if (busy_count == 0) {
                std::unique_lock<std::mutex> lk(wait_mutex);
                wait_cv.notify_all();
            }
        }
    }

    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::mutex queue_mutex;
    std::condition_variable condition;
    std::atomic<bool> stop;
    std::atomic<size_t> busy_count;
    std::mutex wait_mutex;
    std::condition_variable wait_cv;
};

#endif  // THREAD_POOL_HPP