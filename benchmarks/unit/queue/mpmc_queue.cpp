#include <benchmark/benchmark.h>

#include "mpmc_queue.h++"

#include <barrier>
#include <chrono>
#include <cstdint>
#include <thread>
#include <vector>
#include <queue>
#include <mutex>

#include "concurrent_runner.h++"

// A baseline of thread safe queue benchmarking
template <typename T, size_t Alignment>
class MutexQueue {
public:
    MutexQueue(size_t capacity = 1024) {}
    bool try_push(T value) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (stopped_) {
                return false;
            }
            queue_.push(std::move(value));
        }
        cv_.notify_one();
        return true;
    }

    bool try_pop(T& data) {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] {
            return stopped_ || !queue_.empty();
        });

        if (queue_.empty()) {
            return false;
        }

        data = std::move(queue_.front());
        queue_.pop();
        return true;
    }


    void stop() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopped_ = true;
        }
        cv_.notify_all();
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    alignas(Alignment) std::queue<T> queue_;
    bool stopped_ = false;
};


template<typename Queue>
static void BM_ConcurrentTransfer(benchmark::State& state)
{

    const size_t capacity  = state.range(0);
    const size_t items     = state.range(1);
    const size_t producers = state.range(2);
    const size_t consumers = state.range(3);
    
    for (auto _ : state)
    {
        Queue queue(capacity);

        auto produce = [&](size_t id) {
            const size_t lo = items * id / producers;
            const size_t hi = items * (id + 1) / producers;

            for (size_t i = lo; i < hi; ++i) {
                while (!queue.try_push(i)) {}
            }
        };

        auto consume = [&](size_t id)  {
            const size_t count =
                items * (id + 1) / consumers
                - items * id / consumers;

            uint64_t value = 0;
            uint64_t checksum = 0;
            for (size_t i = 0; i < count; ++i)
            {
                while (!queue.try_pop(value)) {}

                checksum += value;
            }
            benchmark::DoNotOptimize(checksum);
        };

        auto secs = benchmark::measure_concurrent(
            benchmark::ThreadGroup{producers, produce},
            benchmark::ThreadGroup{consumers, consume}
          );

        state.SetIterationTime(secs);
    }

    state.SetItemsProcessed(state.iterations() * items);
}

// BENCHMARK_TEMPLATE(BM_ConcurrentTransfer, 8)
//     ->ArgsProduct({
//         {1024},
//         {1 << 20},
//         {1, 2, 4},
//         {1, 2, 4}
//     })
//     ->UseManualTime();
//
// BENCHMARK_TEMPLATE(BM_ConcurrentTransfer, 64)
//     ->ArgsProduct({
//         {1024},
//         {1 << 20},
//         {1, 2, 4},
//         {1, 2, 4}
//     })
//     ->UseManualTime();

BENCHMARK_TEMPLATE(BM_ConcurrentTransfer, MPMCQueue<uint64_t, 128>)
    ->ArgsProduct({
        {1024},
        {1 << 20},
        {1, 2, 4},
        {1, 2, 4}
    })
->UseManualTime();

BENCHMARK_TEMPLATE(BM_ConcurrentTransfer, MutexQueue<uint64_t, 128>)
    ->ArgsProduct({
        {1024},
        {1 << 20},
        {1, 2, 4},
        {1, 2, 4}
    })
    ->UseManualTime();