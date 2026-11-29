
#ifndef CONCAL_WORKER_STATS_H
#define CONCAL_WORKER_STATS_H
#include <atomic>

class alignas(64) WorkerStats {
    private:
    // Because editing of WorkerStats is only executed by one worker thread, not need to use atomic.
    uint64_t _taskExecuted{0};

    uint64_t _stealAttempts{0};
    uint64_t _stealSuccesses{0};

    uint64_t _parkedAttempts{0};
    uint64_t _waitReturns{0};
    uint64_t _totalExecutionNs{0};

    public:
    struct Snapshot {
        uint64_t taskExecuted;
        uint64_t stealAttempts;
        uint64_t stealSuccesses;
        uint64_t parkedAttempts;
        uint64_t waitReturns;
        uint64_t totalExecutionNs;
    };

    void task_executed() noexcept {
        _taskExecuted++;
    }

    void steal_attempted() noexcept {
        _stealAttempts++;
    }

    void steal_succeeded() noexcept {
        _stealSuccesses++;
    }

    void park_attempted() noexcept {
        _parkedAttempts++;
    }

    void total_execution_ns(uint64_t ns) noexcept {
        _totalExecutionNs = ns;
    }

    Snapshot snapshot() const noexcept {
        return {
            _taskExecuted,
            _stealAttempts,
            _stealSuccesses,
            _parkedAttempts,
            _waitReturns,
            _totalExecutionNs,
        };
    }

};


#endif //CONCAL_WORKER_STATS_H
