#include <benchmark/benchmark.h>
#include <pure/runtime.h++>
#include <cstdint>
#include <cstddef>
#include "benchmark_stats.h++"


uint64_t busy_work(uint64_t seed, size_t complexity)
{
    uint64_t x = seed;

    for (size_t i = 0; i < complexity; ++i) {
        x ^= x >> 12;
        x ^= x << 25;
        x ^= x >> 27;
        x *= 0x2545F4914F6CDD1DULL;
    }

    return x;
}

/**
 *
 * @brief benchmark to run a busy-work task without DAG dependency
 *
 */
template<typename Policy>
static void BM_RuntimeWideBusyWorkInOneDim (
    benchmark::State& state)
{
    benchmark::BenchmarkStatsAccumulator accumulator;

    const auto task_count = state.range(0);
    const auto complexity = state.range(1);
    const auto workers = state.range(2);
    const auto spins = state.range(3);

    RuntimeConfiguration config = RuntimeConfiguration::load_from_env();
    config.scheduler.worker_size = workers;
    config.scheduler.worker.spin_before_park = spins;

    Runtime<Policy> runtime{config};

    auto fn = runtime.func_register(busy_work);

    runtime.start();

    for (auto _ : state) {
        std::vector<OutputRef<uint64_t>> outputs;
        outputs.reserve(task_count);

        for (size_t i = 0; i < task_count; ++i) {
            outputs.push_back(runtime.invoke(fn, i + 1, complexity));
        }

        for (auto& output : outputs) {
            auto inner = *output;
            benchmark::DoNotOptimize(inner);
        }
    }

    runtime.shutdown();


    state.SetItemsProcessed(state.iterations() * task_count);
    accumulator.add(runtime.stats_snapshot());
    accumulator.publish(state);
}

struct BenchmarkPolicyConfiguration  : PolicyConfiguration {
    static constexpr bool logging_enable = false;
    static constexpr bool stats_enable = true;
    static constexpr bool tracing_enable = false;
};

struct MPMCInjectionConfiguration : BenchmarkPolicyConfiguration{
    using InjectionQueueT = MPMCTaskQueue;
};

struct MutexInjectionConfiguration : BenchmarkPolicyConfiguration {
    using InjectionQueueT = FixedMutexTaskQueue;
};

struct YieldMPMCInjectionConfiguration : MPMCInjectionConfiguration {
    static constexpr auto idle_strategy = IdleStrategy::Yield;
};

struct SpinThenParkMPMCInjectionConfiguration : MPMCInjectionConfiguration {
    static constexpr auto idle_strategy = IdleStrategy::SpinThenPark;
};

struct NoStealingMPMCInjectionConfiguration : MPMCInjectionConfiguration {
    static constexpr auto stealing_mode = StealingMode::Disabled;
};

#define kArgNames {"tasks", "complexity", "workers", "spins"}

BENCHMARK(BM_RuntimeWideBusyWorkInOneDim<MutexInjectionConfiguration>)
    ->ArgsProduct( {
    {100000},
    {8, 128, 1024},
    {1, 2, 4, 8},
    {0}
    })
    ->ArgNames(kArgNames)
    ->UseRealTime();

BENCHMARK(BM_RuntimeWideBusyWorkInOneDim<MPMCInjectionConfiguration>)
    ->ArgsProduct( {
    {100000},
    {8, 128, 1024},
    {1, 2, 4, 8},
    {0}
    })
    ->ArgNames(kArgNames)
    ->UseRealTime();

BENCHMARK(BM_RuntimeWideBusyWorkInOneDim<NoStealingMPMCInjectionConfiguration>)
    ->ArgsProduct( {
    {100000},
    {8, 128, 1024},
    {1, 2, 4, 8},
    {0}
    })
    ->ArgNames(kArgNames)
->UseRealTime();

BENCHMARK(BM_RuntimeWideBusyWorkInOneDim<YieldMPMCInjectionConfiguration>)
    ->ArgsProduct( {
    {100000},
    {8, 128, 1024},
    {1, 2, 4, 8},
    {0}
    })
    ->ArgNames( kArgNames)
    ->UseRealTime();

BENCHMARK(BM_RuntimeWideBusyWorkInOneDim<SpinThenParkMPMCInjectionConfiguration>)
    ->ArgsProduct( {
    {100000},
    {8, 128, 1024},
    {1, 2, 4, 8},
    {8, 64, 256}
    })
    ->ArgNames( kArgNames)
    ->UseRealTime();
