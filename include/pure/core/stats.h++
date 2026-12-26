
#ifndef CONCAL_STATS_H
#define CONCAL_STATS_H
#include <cstdint>
#include <vector>

namespace arcrill {
    // struct SchedulerStatsSnapshot {
    // uint64_t submitted;
    // uint64_t completed;
    // uint64_t skipped;
    // uint64_t failed;
    // };

    struct WorkerStatsSnapshot {
        uint64_t taskExecuted{};
        uint64_t stealAttempts{};
        uint64_t stealSuccesses{};
        uint64_t stolenTasks{};
        uint64_t parkedAttempts{};
        uint64_t waitReturns{};
        uint64_t totalExecutionNs{};
        uint64_t completed{};
        uint64_t failed{};
        uint64_t skipped{};

        void merge(const WorkerStatsSnapshot& other) noexcept {
            taskExecuted += other.taskExecuted;
            stealAttempts += other.stealAttempts;
            stealSuccesses += other.stealSuccesses;
            stolenTasks += other.stolenTasks;
            parkedAttempts += other.parkedAttempts;
            waitReturns += other.waitReturns;
            totalExecutionNs += other.totalExecutionNs;
            completed += other.completed;
            failed += other.failed;
            skipped += other.skipped;
        }
    };

    struct RuntimeStatsSnapshot {
        // SchedulerStatsSnapshot scheduler;
        WorkerStatsSnapshot total{};
        std::vector<WorkerStatsSnapshot> workers;
    };
}
#endif //CONCAL_STATS_H
