
#ifndef CONCAL_WORKER_STATS_H
#define CONCAL_WORKER_STATS_H
#include <pure/core/defines.h++>
#include <pure/core/stats.h++>

namespace arcrill {
    class alignas(kHardwareCacheLine) WorkerStats {
        private:

        // Because editing of WorkerStats is only executed by one worker thread, not need to use atomic.

        uint64_t _taskExecuted{0};

        uint64_t _stealAttempts{0};
        uint64_t _stealSuccesses{0};

        uint64_t _stolenTasks{0};

        uint64_t _parkedAttempts{0};
        uint64_t _waitReturns{0};

        uint64_t _totalExecutionNs{0}; ///> indicate a time of whole thread running.

        uint64_t _completed{0};
        uint64_t _failed{0};
        uint64_t _skipped{0};

        public:
        using Snapshot = WorkerStatsSnapshot;

        void task_executed() noexcept {
            _taskExecuted++;
        }

        void steal_attempted() noexcept {
            _stealAttempts++;
        }

        void steal_succeeded() noexcept {
            _stealSuccesses++;
        }

        void stolen_task(const uint64_t c) noexcept {
            _stolenTasks += c;
        }

        void park_attempted() noexcept {
            _parkedAttempts++;
        }

        void total_execution_ns(const uint64_t ns) noexcept {
            _totalExecutionNs = ns;
        }

        void completed() noexcept { ++_completed; }
        void failed() noexcept { ++_failed; }
        void skipped() noexcept { ++_skipped; }

        [[nodiscard]] Snapshot snapshot() const noexcept {
            return Snapshot{
                _taskExecuted,
                _stealAttempts,
                _stealSuccesses,
                _stolenTasks,
                _parkedAttempts,
                _waitReturns,
                _totalExecutionNs,
                _completed,
                _failed,
                _skipped
            };
        }
    };
}

#endif //CONCAL_WORKER_STATS_H
