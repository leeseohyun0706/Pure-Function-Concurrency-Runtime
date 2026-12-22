
#ifndef CONCAL_BENCHMARK_STATS_H
#define CONCAL_BENCHMARK_STATS_H

#include <benchmark/benchmark.h>
#include <pure/task/stats.h++>

namespace benchmark {

    class BenchmarkStatsAccumulator {
    private:
        // SchedulerStatsSnapshot _scheduler{};
        WorkerStatsSnapshot _worker{};

        static double ratio(double a, double b) noexcept {
            return b != 0.0 ? a / b : 0.0;
        }
    public:

        void add(const RuntimeStatsSnapshot& snapshot) {
            _worker = snapshot.total;
        }

        void publish(benchmark::State& state) {
            using Counter = benchmark::Counter;
            constexpr auto per_iteration = Counter::kAvgIterations;


            // state.counters["tasks_per_sec"] = Counter(_worker.taskExecuted, Counter::kIsRate);
            state.counters["steal_attempts"] = Counter(_worker.stealAttempts, per_iteration);
            state.counters["steal_successes"] = Counter(_worker.stealSuccesses, per_iteration);
            state.counters["stolen_tasks"] = Counter(_worker.stolenTasks, per_iteration);

            state.counters["steal_success_pct"] =
                100.0 * ratio(
                    _worker.stealSuccesses,
                    _worker.stealAttempts
                );

            state.counters["park_attempts"] =
                Counter(_worker.parkedAttempts, per_iteration);

            state.counters["parks_per_task"] =
                ratio(
                    _worker.parkedAttempts,
                    _worker.taskExecuted
                );

            state.counters["tasks_per_steal"] =
                ratio(_worker.stolenTasks, _worker.stealSuccesses);

            state.counters["tasks_completed"] = Counter(_worker.completed, per_iteration);
            state.counters["tasks_failed"] = Counter(_worker.failed, per_iteration);
            state.counters["tasks_skipped"] = Counter(_worker.skipped, per_iteration);

        }
    };

}

#endif //CONCAL_BENCHMARK_STATS_H
