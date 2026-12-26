// ROCLIC
#include "engine/synchronization/interest.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace {
using Clock = std::chrono::steady_clock;
using Point = Clock::time_point;
using View = std::vector<vimp::protocol::WorldEntity>;
using Views = std::vector<View>;
constexpr std::size_t observers = 512;
double micros(Point start) {
    return std::chrono::duration<double, std::micro>(Clock::now() - start).count();
}

class Workers {
  public:
    explicit Workers(std::size_t count) {
        for (std::size_t i = 0; i < count; ++i)
            threads_.emplace_back([this](const std::stop_token &stop) {
                while (true) {
                    std::packaged_task<void()> task;
                    {
                        std::unique_lock lock(mutex_);
                        ready_.wait(lock, stop, [&] { return !queue_.empty(); });
                        if (queue_.empty())
                            return;
                        task = std::move(queue_.front());
                        queue_.pop_front();
                    }
                    space_.notify_one();
                    task();
                }
            });
    }

    template<class F>
    std::future<void> dispatch(F fn) {
        std::packaged_task<void()> task(std::move(fn));
        auto future = task.get_future();
        {
            std::unique_lock lock(mutex_);
            if (queue_.size() == capacity) {
                ++waits;
                space_.wait(lock, [&] { return queue_.size() < capacity; });
            }
            queue_.push_back(std::move(task));
            high = std::max(high, queue_.size());
        }
        ready_.notify_one();
        return future;
    }

    static constexpr std::size_t capacity = 8;
    std::size_t high = 0, waits = 0;

  private:
    std::mutex mutex_;
    std::condition_variable_any ready_;
    std::condition_variable space_;
    std::deque<std::packaged_task<void()>> queue_;
    std::vector<std::jthread> threads_;
};

struct Scene {
    View world;
    vimp::WorldInterest interest{12};
    Scene() {
        for (int i = 0; i < 1024; ++i)
            world.push_back({{static_cast<vimp::EntityId>(i + 1), (i % 32) * 1800, (i / 32) * 1800, 0},
                             vimp::EntityKind::Player});
        interest.rebuild(world);
    }
    void select(Views &out, std::size_t begin, std::size_t end) const {
        for (auto i = begin; i < end; ++i) {
            const auto &p = world[(i * 37) % world.size()].position;
            out[i] = interest.select(world, {p.xMm, p.yMm, 0}, p.id, {}, 64);
        }
    }
};

// ROCLIC
struct Timing {
    double wait = 0, execution = 0;
};

double percentile(std::vector<double> values, std::size_t pct) {
    std::ranges::sort(values);
    return values[(values.size() * pct - 1) / 100];
}

void trial(const Scene &scene, const Views &expected, std::size_t workers, std::size_t batch,
           bool reuse, int rounds) {
    const auto setup = Clock::now();
    std::unique_ptr<Workers> pool;
    if (workers && reuse)
        pool = std::make_unique<Workers>(workers);
    const auto setupUs = micros(setup);
    const auto chunks = observers / batch;
    std::vector<double> total, queue, execution, submit, barrier;
    for (int round = 0; round < rounds; ++round) {
        Views actual(observers);
        std::vector<Timing> times(chunks);
        std::vector<std::future<void>> pending;
        pending.reserve(chunks);
        const auto start = Clock::now();
        if (!workers) {
            scene.select(actual, 0, observers);
            times.front().execution = micros(start);
        } else if (!reuse) {
            std::vector<std::jthread> threads;
            threads.reserve(workers);
            for (std::size_t i = 0; i < workers; ++i)
                threads.emplace_back([&, i, sent = Clock::now()] {
                    times[i].wait = micros(sent);
                    const auto begin = Clock::now();
                    scene.select(actual, i * batch, (i + 1) * batch);
                    times[i].execution = micros(begin);
                });
        } else {
            try {
                for (std::size_t i = 0; i < chunks; ++i)
                    pending.push_back(pool->dispatch([&, i, sent = Clock::now()] {
                        times[i].wait = micros(sent);
                        const auto begin = Clock::now();
                        scene.select(actual, i * batch, (i + 1) * batch);
                        times[i].execution = micros(begin);
                    }));
                submit.push_back(micros(start));
                const auto join = Clock::now();
                for (auto &job : pending)
                    job.get();
                barrier.push_back(micros(join));
            } catch (...) {
                // Jobs borrow this round's storage, even if a sibling throws.
                for (auto &job : pending)
                    if (job.valid())
                        job.wait();
                throw;
            }
        }
        total.push_back(micros(start));
        if (actual != expected)
            throw std::runtime_error("Concurrent interest mismatch");
        for (const auto &t : times) {
            queue.push_back(t.wait);
            execution.push_back(t.execution);
        }
    }
    const auto median = [](const auto &v) { return v.empty() ? 0.0 : percentile(v, 50); };
    std::cout << (pool ? "pool" : workers ? "new" : "sequential") << ',' << workers << ','
              << batch << ',' << rounds << ',' << setupUs << ',' << median(total) << ','
              << percentile(total, 95) << ',' << median(submit) << ',' << median(barrier) << ','
              << percentile(queue, 95) << ',' << median(execution) << ',' << (pool ? pool->high : 0)
              << ',' << (pool ? pool->waits : 0) << '\n';
}
} // namespace

int main(int argc, char **) {
    const Scene scene;
    Views expected(observers);
    scene.select(expected, 0, observers);
    if (std::ranges::any_of(expected, [](const auto &view) { return view.empty(); }))
        throw std::runtime_error("Missing selection");
    const int rounds = argc == 1 ? 19 : 2;
    std::cout << "mode,workers,batch,rounds,setup_us,total_us,total_p95_us,submit_us,join_us,"
                 "dispatch_p95_us,task_us,max_queue,blocked_submissions\n";
    trial(scene, expected, 0, observers, false, rounds);
    for (std::size_t workers : {1U, 2U, 4U}) {
        trial(scene, expected, workers, observers / workers, false, rounds);
        for (std::size_t batch : {observers / workers, std::size_t{16}, std::size_t{1}})
            trial(scene, expected, workers, batch, true, rounds);
    }
}
// ROCLIC
