
#ifndef CONCAL_BENCHMARK_CONFIGURATION_H
#define CONCAL_BENCHMARK_CONFIGURATION_H
#include <cstddef>
#include <pure/core/configuration.h++>
#include <benchmark/benchmark.h>

using namespace arcrill;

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

#endif //CONCAL_BENCHMARK_CONFIGURATION_H
