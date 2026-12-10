#include "speculor/concurrency/thread_pool.hpp"
#include <iostream>
#include <thread>
#include <queue>
#include <functional>
#include <future>
#include <atomic>
#include <vector>
#include <mutex>

namespace speculor {

ThreadPool::ThreadPool(size_t num_threads) {
    if (num_threads == 0) {
        throw std::invalid_argument("ThreadPool requires at least one worker");
    }
    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this] {
            worker_loop();
        });
    }
}

ThreadPool::~ThreadPool() {
    stop();
}

void ThreadPool::worker_loop() {
    while (true) {
        std::function<void()> task;

        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            condition_.wait(lock, [this] { return stop_ || !tasks_.empty(); });

            if (stop_ && tasks_.empty()) {
                return;
            }

            task = std::move(tasks_.front());
            tasks_.pop();
        }

        active_tasks_.fetch_add(1, std::memory_order_relaxed);
        try {
            task();
        } catch (const std::exception& e) {
            std::cerr << "Thread pool task exception: " << e.what() << std::endl;
        }
        active_tasks_.fetch_sub(1, std::memory_order_relaxed);
    }
}


void ThreadPool::stop() {
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        stop_ = true;
    }
    condition_.notify_all();

    for (std::thread& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

size_t ThreadPool::size() const {
    return workers_.size();
}

size_t ThreadPool::active_tasks() const {
    return active_tasks_.load(std::memory_order_relaxed);
}

} // namespace speculor