#include "internal.hpp"
#include <algorithm>
#include <atomic>
#include <charconv>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <exception>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

namespace {
using namespace lab::runtime;
// Owns worker threads and the task queue. A map invocation waits for all its
// submitted tasks before releasing the callback environment and result slots.
class Pool {
    std::vector<std::thread> workers;
    std::deque<std::function<void()>> tasks;
    std::mutex mutex;
    std::condition_variable ready;
    bool stop = false;

  public:
    Pool() {
        std::size_t n = 1;
        if (auto raw = std::getenv("LAB_THREADS")) {
            std::string s = raw;
            unsigned long long parsed = 0;
            auto r = std::from_chars(s.data(), s.data() + s.size(), parsed);
            if (s.empty() || r.ec != std::errc{} || r.ptr != s.data() + s.size() || parsed == 0 ||
                parsed > 1024)
                error("LAB_THREADS must be an integer in 1..1024");
            n = static_cast<std::size_t>(parsed);
        }
        try {
            for (std::size_t i = 0; i < n; ++i)
                workers.emplace_back([this] {
                    for (;;) {
                        std::function<void()> task;
                        {
                            std::unique_lock<std::mutex> lock(mutex);
                            ready.wait(lock, [&] { return stop || !tasks.empty(); });
                            if (stop && tasks.empty())
                                return;
                            task = std::move(tasks.front());
                            tasks.pop_front();
                        }
                        // 队列锁只保护领取任务；执行时释放，否则工作线程会被串行化。
                        task();
                    }
                });
        } catch (...) {
            shutdown();
            throw;
        }
    }
    std::size_t count() const { return workers.size(); }
    void submit(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(mutex);
            tasks.push_back(std::move(task));
        }
        ready.notify_one();
    }
    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(mutex);
            stop = true;
        }
        ready.notify_all();
        for (auto &w : workers)
            if (w.joinable())
                w.join();
    }
    ~Pool() { shutdown(); }
};
Pool &pool() {
    static Pool p;
    return p;
}
} // namespace

using namespace lab::runtime;
extern "C" {
I lab_parallel(I input, I environment, I (*callback)(I, I, I), I composite) {
    // Pool configuration is checked even for empty input.
    auto &executor = pool();
    auto &source = object(input);
    I result = make_object(source.values.size());
    auto &dest = object(result);
    std::fill(dest.composite.begin(), dest.composite.end(), composite != 0);
    std::atomic<std::size_t> next{0};
    std::mutex mutex;
    std::condition_variable finished;
    std::size_t remaining = 0;
    std::exception_ptr failure;
    std::size_t failed_index = source.values.size();
    // 预先固定结果大小，不在工作线程 resize。每个下标只被一个线程领取并写入。
    auto task = [&] {
        for (;;) {
            auto i = next.fetch_add(1);
            if (i >= source.values.size())
                break;
            try {
                dest.values[i] = callback(static_cast<I>(i), source.values[i], environment);
            } catch (...) {
                std::lock_guard<std::mutex> lock(mutex);
                // 保留最小输入下标的错误，而不是最先完成/抛错的线程。
                if (i < failed_index) {
                    failed_index = i;
                    failure = std::current_exception();
                }
            }
        }
        {
            std::lock_guard<std::mutex> lock(mutex);
            --remaining;
            // 必须在锁内通知：调用线程取得同一把锁后才可观察 remaining == 0。
            // 若解锁后再 notify，它可能已返回并销毁栈上的 finished 条件变量。
            finished.notify_one();
        }
    };
    // A submission failure must still wait for all successfully queued tasks.
    std::exception_ptr submission;
    for (std::size_t k = 0; k < std::min(executor.count(), source.values.size()); ++k) {
        {
            std::lock_guard<std::mutex> lock(mutex);
            ++remaining;
        }
        try {
            executor.submit(task);
        } catch (...) {
            std::lock_guard<std::mutex> lock(mutex);
            --remaining;
            submission = std::current_exception();
            break;
        }
    }
    {
        std::unique_lock<std::mutex> lock(mutex);
        finished.wait(lock, [&] { return remaining == 0; });
    }
    if (submission)
        std::rethrow_exception(submission);
    if (failure)
        std::rethrow_exception(failure);
    return result;
}
} // extern "C"
