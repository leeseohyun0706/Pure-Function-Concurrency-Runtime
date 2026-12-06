
#ifndef CONCAL_STATS_H
#define CONCAL_STATS_H
#include <cstdint>
#include <vector>

struct SchedulerStatsSnapshot {
    uint64_t submitted;
    uint64_t completed;
    uint64_t skipped;
    uint64_t failed;
};


struct WorkerStatsSnapshot {
    uint64_t taskExecuted;
    uint64_t stealAttempts;
    uint64_t stealSuccesses;
    uint64_t stolenTasks;
    uint64_t parkedAttempts;
    uint64_t waitReturns;
    uint64_t totalExecutionNs;
};

struct RuntimeStatsSnapshot {
    SchedulerStatsSnapshot scheduler;
    std::vector<WorkerStatsSnapshot> workers;
};
#endif //CONCAL_STATS_H
