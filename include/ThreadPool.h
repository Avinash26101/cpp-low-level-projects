#pragma once

#include "LockFreeQueue.h"

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

class ThreadPool {
public:
    explicit ThreadPool(std::size_t workerCount);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    void enqueue(std::function<void()> job);

private:
    void workerLoop();

    bool stopping_;
    std::mutex mutex_;
    std::condition_variable cv_;
    LockFreeQueue<std::function<void()>> jobs_;
    std::vector<std::thread> workers_;
};
