
#ifndef CONCAL_BENCHMARK_LATENCY_H
#define CONCAL_BENCHMARK_LATENCY_H

#include <benchmark/benchmark.h>
#include <string>
#include <pure/metrics/latency_summary.h++>
namespace benchmark {

    class BenchmarkLatencyPublisher {
    private:
        static void publish_summary(
            benchmark::State& state,
            const std::string& prefix,
            const LatencySummary& summary
        ) {
            state.counters[prefix + "_samples"] =
                summary.samples;

            auto publish = [&](
                const char* name,
                const std::optional<uint64_t>& value
            ) {
                if (value) {
                    state.counters[prefix + name] =
                        static_cast<double>(*value);
                }
            };

            publish("_p50_ns", summary.p50);
            publish("_p90_ns", summary.p90);
            publish("_p95_ns", summary.p95);
            publish("_p99_ns", summary.p99);
            publish("_p999_ns", summary.p999);
        }

    public:
        static void publish(
            benchmark::State& state,
            const RuntimeLatencySnapshot& snapshot
        ) {
            publish_summary(
                state,
                "scheduling",
                snapshot.scheduling_total
            );

            for (const auto& worker : snapshot.workers) {

                const auto prefix =
                    "worker_" +
                    std::to_string(worker.workerId._value) +
                    "_scheduling";

                publish_summary(
                    state,
                    prefix,
                    worker.scheduling
                );
            }
        }
    };
}
#endif //CONCAL_BENCHMARK_LATENCY_H
