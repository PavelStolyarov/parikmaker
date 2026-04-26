#pragma once
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>

class ThreadPool {
    std::vector<std::thread> workers_;

    std::queue<std::function<void()>> tasks_;

    std::mutex mtx_;

    std::condition_variable cv_;

    bool stop_ = false;

public:
    explicit ThreadPool(size_t n) {
        workers_.reserve(n);

        for (size_t i = 0; i < n; ++i) {
            workers_.emplace_back([this]() {
                while (true) {
                    std::function<void()> task;

                    {
                        std::unique_lock lock(mtx_);
                        cv_.wait(lock, [this] {
                            return !tasks_.empty() || stop_;
                            });

                        if (stop_ && tasks_.empty()) return;

                        task = std::move(tasks_.front());
                        tasks_.pop();
                    }
                    task();
                }
                });
        }
    }

    template<typename F, typename... Args>
    auto submit(F&& f, Args&&... args) {
        using RetType = std::invoke_result_t<F, Args...>;

        auto task = std::make_shared<std::packaged_task<RetType()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<RetType> future = task->get_future();

        {
            std::lock_guard lock(mtx_);

            if (stop_) throw std::runtime_error("ThreadPool is stopped");

            tasks_.emplace([task]() { (*task)(); });
        }

        // Будим один спящий поток
        cv_.notify_one();

        return future;
    }

    ~ThreadPool() {
        {
            std::lock_guard lock(mtx_);
            stop_ = true;
        }
        cv_.notify_all();

        for (auto& w : workers_) {
            if (w.joinable()) w.join();
        }
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
};