#pragma once
#include <algorithm>
#include <condition_variable>
#include <deque>
#include <future>
#include <mutex>
#include <thread>
#include <vector>

namespace ashen {
// Bounded submission. Tasks may run inline under pressure or on nested submission.
// Futures transport exceptions to the owner of the input snapshot.
class Scheduler {
    using Work = std::packaged_task<void()>;
    std::mutex guard;
    std::condition_variable signal;
    std::deque<Work> pending;
    std::vector<std::thread> pool;
    bool stopping = false;
    static inline thread_local bool inside = false;

    void run() {
        inside = true;
        for (;;) {
            std::unique_lock lock(guard);
            signal.wait(lock, [&] { return stopping || !pending.empty(); });
            if (pending.empty())
                return;
            auto next = std::move(pending.front());
            pending.pop_front();
            lock.unlock();
            next();
        }
    }

  public:
    explicit Scheduler(unsigned n = 2) {
        for (unsigned j = 0; j < std::min(4u, n); j++) {
            try {
                pool.emplace_back(&Scheduler::run, this);
            } catch (const std::system_error&) {
                break;
            }
        }
    }
    ~Scheduler() {
        {
            std::lock_guard lock(guard);
            stopping = true;
        }
        signal.notify_all();
        for (auto& thread : pool)
            thread.join();
    }
    template <class F> auto submit(F fn) {
        std::packaged_task<std::invoke_result_t<F>()> task(std::move(fn));
        auto result = task.get_future();
        std::unique_lock lock(guard);
        if (inside || stopping || pool.empty() || pending.size() >= 48) {
            lock.unlock();
            task();
        } else {
            pending.emplace_back([f = std::move(task)]() mutable { f(); });
            lock.unlock();
            signal.notify_one();
        }
        return result;
    }
};
inline Scheduler& jobs() {
    static Scheduler shared;
    return shared;
}
} // namespace ashen
