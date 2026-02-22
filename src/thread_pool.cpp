#include "thread_pool.hpp"

ThreadPool::ThreadPool(size_t num_threads) {
    if (num_threads == 0) num_threads = std::thread::hardware_concurrency();
    workers.reserve(num_threads);
    for (size_t i = 0; i < num_threads; ++i) {
        workers.emplace_back(&ThreadPool::worker, this);
    }
}

ThreadPool::~ThreadPool() {
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
    }
    condition.notify_all();

    for (auto& t : workers) {
        if (t.joinable()) t.join();
    }
}

void ThreadPool::worker() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            condition.wait(lock, [this] { return stop || !tasks.empty(); });
            if (stop && tasks.empty()) return;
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

void ThreadPool::wait() {
    std::unique_lock<std::mutex> lock(wait_mutex);
    wait_cv.wait(lock, [this] {
        std::lock_guard<std::mutex> qlock(queue_mutex);
        return busy_count == 0 && tasks.empty();
    });
}

template <typename F, typename... Args>
void ThreadPool::submit(F&& f, Args&&... args) {
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        if (stop) throw std::runtime_error("Pool stopped");
        tasks.emplace([f = std::forward<F>(f), args_tuple = std::make_tuple(std::forward<Args>(args)...)]() mutable {
            std::apply(std::forward<F>(f), std::move(args_tuple));
        });
    }
    condition.notify_one();
}