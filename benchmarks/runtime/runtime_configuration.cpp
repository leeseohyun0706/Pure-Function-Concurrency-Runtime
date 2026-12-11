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

    RuntimeConfiguration bulk_global_transfer(size_t batch_size) {

        auto config = baseline();

        config.scheduler.bulk_transfer = true;
        config.scheduler.global_queue_batch_size = batch_size;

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

    auto fn2 = runtime.func_register([&runtime, fn](uint64_t a, size_t b) {
        return runtime.invoke(fn, a, b);
    });

    runtime.start();

    const auto task_count = state.range(0);
    const auto complexity = state.range(1);

    for (auto _ : state) {
        std::vector<OutputRef<OutputRef<uint64_t>>> outputs;
        outputs.reserve(task_count);

        for (size_t i = 0; i < task_count; ++i) {
            outputs.push_back(runtime.invoke(fn2, i + 1, complexity));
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

#define FFF_BENCH_COMPLEXITY_ARGS {8, 16, 32}
#define FFF_BENCH_TASK_COUNTS_ARGS {100000}


BENCHMARK_CAPTURE(BM_Runtime, NoSteal, no_stealing())
    ->ArgsProduct( {
    FFF_BENCH_TASK_COUNTS_ARGS,
    FFF_BENCH_COMPLEXITY_ARGS
    })
    ->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, SingleSteal, single_stealing())
->ArgsProduct( {
FFF_BENCH_TASK_COUNTS_ARGS,
FFF_BENCH_COMPLEXITY_ARGS
})
->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, BulkSteal4, bulk_stealing(4))
->ArgsProduct( {
FFF_BENCH_TASK_COUNTS_ARGS,
FFF_BENCH_COMPLEXITY_ARGS
})
->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, BulkSteal8, bulk_stealing(8))
->ArgsProduct( {
FFF_BENCH_TASK_COUNTS_ARGS,
FFF_BENCH_COMPLEXITY_ARGS
})
->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, BulkSteal16, bulk_stealing(16))
->ArgsProduct( {
FFF_BENCH_TASK_COUNTS_ARGS,
FFF_BENCH_COMPLEXITY_ARGS
})
->UseRealTime();

BENCHMARK_CAPTURE(BM_Runtime, BulkSteal32, bulk_stealing(32))
->ArgsProduct( {
FFF_BENCH_TASK_COUNTS_ARGS,
FFF_BENCH_COMPLEXITY_ARGS
})
->UseRealTime();

// BENCHMARK_CAPTURE(BM_Runtime, BulkGlobalTransfer4, bulk_global_transfer(4))
// ->Args({100000, 32})->UseRealTime();
//
// BENCHMARK_CAPTURE(BM_Runtime, BulkGlobalTransfer8, bulk_global_transfer(8))
// ->Args({100000, 32})->UseRealTime();
//
// BENCHMARK_CAPTURE(BM_Runtime, BulkGlobalTransfer16, bulk_global_transfer(16))
// ->Args({100000, 32})->UseRealTime();
//
// BENCHMARK_CAPTURE(BM_Runtime, BulkGlobalTransfer32, bulk_global_transfer(32))
//     ->Args({100000, 32})->UseRealTime();