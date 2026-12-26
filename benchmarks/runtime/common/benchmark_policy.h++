
#ifndef CONCAL_BENCHMARK_POLICY_H
#define CONCAL_BENCHMARK_POLICY_H

#include <pure/core/configuration.h++>


template<
    typename Queue = MPMCTaskQueue,
    IdleStrategy Idle = IdleStrategy::Park,
    StealingMode Stealing = StealingMode::Bulk,
    RefillMode Refill = RefillMode::Bulk,
    bool EnableStats = true,
    typename Allocator = DefaultAllocator
>
struct BenchmarkPolicy : PolicyConfiguration {
    using InjectionQueueT = Queue;
    using TaskAllocatorT = Allocator;

    static constexpr auto idle_strategy = Idle;
    static constexpr auto stealing_mode = Stealing;
    static constexpr auto refill_mode = Refill;

    static constexpr bool logging_enable = false;
    static constexpr bool tracing_enable = false;
    static constexpr bool stats_enable = EnableStats;
    static constexpr bool latency_enable = true;

    using VictimSelectionT = RandomStartSelection;

    static constexpr size_t injection_queue_capacity = 1 << 17;
};

#endif //CONCAL_BENCHMARK_POLICY_H
