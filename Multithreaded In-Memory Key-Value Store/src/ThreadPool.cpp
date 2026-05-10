#include "ThreadPool.h"

#include <stdexcept>
#include <thread>
#include <utility>

ThreadPool::ThreadPool(std::size_t workerCount) : stopping_(false), jobs_(65536) {
    if (workerCount == 0) {
        throw std::invalid_argument("workerCount must be greater than zero");
    }

    workers_.reserve(workerCount);
    for (std::size_t i = 0; i < workerCount; ++i) {
        workers_.emplace_back([this] { workerLoop(); });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
    }
    cv_.notify_all();

    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::enqueue(std::function<void()> job) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopping_) {
            return;
        }
    }
    while (!jobs_.tryPush(job)) {
        std::this_thread::yield();
    }
    cv_.notify_one();
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> job;
        if (jobs_.tryPop(job)) {
            job();
            continue;
        }

        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this, &job] {
                if (jobs_.tryPop(job)) {
                    return true;
                }
                return stopping_;
            });
            if (!job && stopping_) {
                return;
            }
        }

        if (job) {
            job();
        }
    }
}
