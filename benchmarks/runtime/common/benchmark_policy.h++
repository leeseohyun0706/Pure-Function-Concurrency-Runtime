
#ifndef CONCAL_BENCHMARK_POLICY_H
#define CONCAL_BENCHMARK_POLICY_H

#include <pure/configuration.h++>

template<
    typename Queue = MPMCTaskQueue,
    IdleStrategy Idle = IdleStrategy::Park,
    StealingMode Stealing = StealingMode::Bulk,
    RefillMode Refill = RefillMode::Bulk,
    bool EnableStats = true
>
struct BenchmarkPolicy : PolicyConfiguration {
    using InjectionQueueT = Queue;

    static constexpr auto idle_strategy = Idle;
    static constexpr auto stealing_mode = Stealing;
    static constexpr auto refill_mode = Refill;

    static constexpr bool logging_enable = false;
    static constexpr bool tracing_enable = false;
    static constexpr bool stats_enable = EnableStats;
};

#endif //CONCAL_BENCHMARK_POLICY_H
