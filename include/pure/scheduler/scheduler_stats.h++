
#ifndef CONCAL_SCHEDULER_STATS_H
#define CONCAL_SCHEDULER_STATS_H
#include <atomic>
#include <pure/defines.h++>
#include <pure/task/stats.h++>

class alignas(kHardwareCacheLine) SchedulerStats {
    private:
    std::atomic<uint64_t> _submitted{0};
    std::atomic<uint64_t> _completed{0};
    std::atomic<uint64_t> _skipped{0};
    std::atomic<uint64_t> _failed{0};
    public:

    using Snapshot = SchedulerStatsSnapshot;

    void submitted() noexcept {
        _submitted.fetch_add(1, std::memory_order_relaxed);
    }
    void completed() noexcept {
        _completed.fetch_add(1, std::memory_order_relaxed);
    }
    void failed() noexcept {
        _failed.fetch_add(1, std::memory_order_relaxed);
    }
    void skipped() noexcept {
        _skipped.fetch_add(1, std::memory_order_relaxed);
    }

    Snapshot snapshot() const noexcept {
        return Snapshot{
            _submitted.load(std::memory_order_relaxed),
            _completed.load(std::memory_order_relaxed),
            _skipped.load(std::memory_order_relaxed),
            _failed.load(std::memory_order_relaxed)
        };
    }
};

#endif //CONCAL_SCHEDULER_STATS_H
