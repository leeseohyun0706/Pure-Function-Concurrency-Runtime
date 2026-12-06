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

namespace benchmark_config {

    struct WorkloadConfig {
        size_t task_count = 100000;
        size_t task_complexity = 128;
    };

    struct BenchmarkConfig {
        RuntimeConfiguration runtime;
        WorkloadConfig workload;
    };

    RuntimeConfiguration baseline()
    {
        return RuntimeConfiguration{};
    }

    RuntimeConfiguration no_stealing() {
        auto config = baseline();

        config.scheduler.work_stealing = false;
        config.scheduler.bulk_stealing = false;

        return config;
    }

    RuntimeConfiguration single_stealing()
    {
        auto config = baseline();

        config.scheduler.work_stealing = true;
        config.scheduler.bulk_stealing = false;

        return config;
    }

    RuntimeConfiguration bulk_stealing(size_t batch_size)
    {
        auto config = single_stealing();

        config.scheduler.bulk_stealing = true;
        config.scheduler.bulk_stealing_batch_size = batch_size;

        return config;
    }

}


static void BM_Runtime(
    benchmark::State& state,
    RuntimeConfiguration config)
{
    benchmark::BenchmarkStatsAccumulator accumulator;

    Runtime runtime{config};

    auto fn = runtime.func_register(busy_work);
    auto fn2 = runtime.func_register([](const PureFunc<uint64_t(uint64_t, size_t)>& f, uint64_t a, size_t b) {
        // auto res =  r->invoke(f, a, b);
        // return *res.wait_and_get();
    });

    runtime.start();

    const auto task_count = state.range(0);
    const auto complexity = state.range(1);

    for (auto _ : state) {
        std::vector<OutputRef<uint64_t>> outputs;
        outputs.reserve(task_count);

        for (size_t i = 0; i < task_count; ++i) {
            outputs.push_back(runtime.invoke(fn, i + 1, complexity));
        }

        for (auto& output : outputs) {
            benchmark::DoNotOptimize(output.wait_and_get());
        }
    }

    runtime.shutdown();


    state.SetItemsProcessed(
        state.iterations() * task_count
        );

    accumulator.add(runtime.stats_snapshot());
    accumulator.publish(state);
}

using namespace benchmark_config;

BENCHMARK_CAPTURE(BM_Runtime, NoSteal, no_stealing())
    ->Args({100000, 16})->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, Single, single_stealing())
    ->Args({100000, 16})->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, Bulk4, bulk_stealing(4))
    ->Args({100000, 16})->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, Bulk8, bulk_stealing(8))
    ->Args({100000, 16})->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, Bulk16, bulk_stealing(16))
    ->Args({100000, 16})->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, Bulk32, bulk_stealing(32))
    ->Args({100000, 16})->UseRealTime();