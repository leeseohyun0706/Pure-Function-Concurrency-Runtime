
#ifndef CONCAL_BENCHMARK_CONFIGURATION_H
#define CONCAL_BENCHMARK_CONFIGURATION_H
#include <cstddef>
#include <pure/configuration.h++>
#include <benchmark/benchmark.h>

struct WorkloadParameters {
    size_t task_count;
    size_t complexity;
};

struct WorkloadResult {
    size_t item_processed = 0;
};

struct BenchmarkConfiguration {
    WorkloadParameters params;

    size_t workers;
    size_t spins;

    static BenchmarkConfiguration from_state(const benchmark::State& state) {
        return {
            .params = {
                .task_count = static_cast<size_t>(state.range(0)),
                .complexity = static_cast<size_t>(state.range(1))
            },
            .workers = static_cast<size_t>(state.range(2)),
            .spins = static_cast<size_t>(state.range(3))
        };
    }

    RuntimeConfiguration make_runtime_config() const {
        RuntimeConfiguration config{};

        config.scheduler.worker_size = workers;
        config.scheduler.worker.spin_before_park = spins;

        config.logging.enable = false;
        config.tracing.enable = false;

        return config;
    }
};

inline uint64_t busy_work(uint64_t seed, size_t complexity)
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


#endif //CONCAL_BENCHMARK_CONFIGURATION_H
