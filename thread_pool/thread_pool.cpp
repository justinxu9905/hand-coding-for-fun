#include <queue>
#include <vector>
#include <thread>
#include <functional>
#include <mutex>
#include <condition_variable>

class ThreadPool {
private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> task_queue_;

    std::mutex mtx_;
    std::condition_variable cv_;

    bool stopped_;

    void worker_loop() {
        while (true) {
            std::function<void()> task;

            {
                std::unique_lock<std::mutex> lock(mtx_);
                cv_.wait(lock, [this]() {
                    return stopped_ || !task_queue_.empty();
                });

                if (stopped_ && task_queue_.empty()) {
                    break;
                }

                task = std::move(task_queue_.front());
                task_queue_.pop();
            }

            try {
                task();
            } catch (...) {

            }
        }
    }
public:
    explicit ThreadPool(size_t num_threads) : stopped_(false) {
        if (num_threads == 0) {
            throw std::invalid_argument("empty thread pool");
        }

        try {
            for (size_t i = 0; i < num_threads; i++) {
                workers_.emplace_back([&]() {
                    worker_loop();
                });
            }
        } catch (...) {
            shutdown();
        }
    }

    ~ThreadPool() {
        shutdown();
    }

    void submit(std::function<void()> task) {
        {
            std::unique_lock<std::mutex> lock(mtx_);

            if (stopped_) {
                throw std::runtime_error("thread pool stopped");
            }

            task_queue_.push(std::move(task));
        }

        cv_.notify_one();
    }

    void shutdown() {
        {
            std::unique_lock<std::mutex> lock(mtx_);
            stopped_ = true;
        }

        cv_.notify_all();

        for (auto& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
};