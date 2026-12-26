
#ifndef CONCAL_RUNTIME_RUNNER_H
#define CONCAL_RUNTIME_RUNNER_H

#include <benchmark/benchmark.h>

#include "benchmark_latency.h++"
#include "benchmark_policy.h++"
#include "benchmark_configuration.h++"
#include "benchmark_stats.h++"

inline void StandardArguments(benchmark::Benchmark* b) {
    b->ArgsProduct({
    {100000},
    {8, 128, 1024, 8192},
    {1, 2, 4, 8},
    {0}
    });
    b->ArgNames({"tasks", "complexity", "workers", "spins"});
}

inline void SpinArguments(benchmark::Benchmark* b) {
    b->ArgsProduct({
    {100000},
    {8, 128, 1024, 8192},
    {1, 2, 4, 8},
    {8, 64, 256}
    });
    b->ArgNames({"tasks", "complexity", "workers", "spins"});
}


template<typename Policy, typename Workload>
void BM_Runtime (
    benchmark::State& state)
{
    benchmark::BenchmarkLatencyPublisher latencyPublisher;
    benchmark::BenchmarkStatsAccumulator accumulator;

    auto params = BenchmarkConfiguration::from_state(state);
    auto config = params.make_runtime_config();

    Runtime<Policy> runtime{config};
    Workload workload{params.params};

    auto context = workload.setup(runtime);

    runtime.start();

    size_t total_processed = 0;

    for (auto _ : state) {
        const auto result = workload.run(runtime, context);
        total_processed += result.item_processed;
    }

    runtime.shutdown();

    state.SetItemsProcessed(static_cast<int64_t>(total_processed));

    if constexpr (Policy::stats_enable) {
        accumulator.add(runtime.stats_snapshot());
        accumulator.publish(state);
    }
    if constexpr (Policy::latency_enable)
        latencyPublisher.publish(state, runtime.latency_snapshot());

    state.counters["tasks_count"] = params.params.task_count;
    state.counters["complexity"] = params.params.complexity;
    state.counters["workers"] = params.workers;
    state.counters["spins"] = params.spins;
}

#endif //CONCAL_RUNTIME_RUNNER_H
