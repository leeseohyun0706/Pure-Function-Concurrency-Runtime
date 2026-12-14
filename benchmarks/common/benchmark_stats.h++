
#ifndef CONCAL_BENCHMARK_STATS_H
#define CONCAL_BENCHMARK_STATS_H

#include <benchmark/benchmark.h>
#include "pure/stats.h++"

namespace benchmark {

    class BenchmarkStatsAccumulator {
    private:
        SchedulerStatsSnapshot _scheduler{};
        WorkerStatsSnapshot _worker{};

        uint64_t _samples{0};
        double _balanceSum{0};

        static double ratio(double a, double b) noexcept {
            return b != 0.0 ? a / b : 0.0;
        }
    public:
        void add(const RuntimeStatsSnapshot& snapshot) {
            const auto& s = snapshot.scheduler;

            _scheduler.completed += s.completed;
            _scheduler.failed += s.failed;
            _scheduler.submitted += s.submitted;
            _scheduler.skipped += s.skipped;

            for (const auto& w : snapshot.workers) {
                _worker.parkedAttempts += w.parkedAttempts;
                _worker.stealAttempts += w.stealAttempts;
                _worker.stealSuccesses += w.stealSuccesses;
                _worker.stolenTasks += w.stolenTasks;
                _worker.taskExecuted += w.taskExecuted;
                _worker.totalExecutionNs += w.totalExecutionNs;
                _worker.waitReturns += w.waitReturns;
            }

            ++_samples;
        }

        void publish(benchmark::State& state) {
            using Counter = benchmark::Counter;
            constexpr auto per_iteration = Counter::kAvgIterations;

            state.counters["tasks_submitted"] = Counter(_scheduler.submitted, per_iteration);
            state.counters["tasks_completed"] = Counter(_scheduler.completed, per_iteration);
            state.counters["tasks_failed"] = Counter(_scheduler.failed, per_iteration);
            state.counters["tasks_skipped"] = Counter(_scheduler.skipped, per_iteration);

            state.counters["tasks_per_sec"] = Counter(_worker.taskExecuted, Counter::kIsRate);
            state.counters["steal_attempts"] = Counter(_worker.stealAttempts, per_iteration);
            state.counters["steal_successes"] = Counter(_worker.stealSuccesses, per_iteration);
            state.counters["stolen_tasks"] = Counter(_worker.stolenTasks, per_iteration);

            state.counters["steal_success_pct"] =
                100.0 * ratio(
                    _worker.stealSuccesses,
                    _worker.stealAttempts
                );

            state.counters["steal_success_rate"] =
                ratio(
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

        }
    };

}

#endif //CONCAL_BENCHMARK_STATS_H
