
#ifndef CONCAL_SCHEDULERPOLICY_H
#define CONCAL_SCHEDULERPOLICY_H

#include <pure/task/task.h++>
#include <pure/core/configuration.h++>
#include <pure/core/aliases.h++>

#include <pure/concurrency/mpmc_queue.h++>
#include <pure/concurrency/mutex_queue.h++>

#include <spdlog/spdlog.h>
#include <span>

namespace arcrill {
    struct DisabledOverflowQueue {};

    template<
        typename Queue = MPMCTaskQueue,
        bool bulk_enable = true,
        bool overflow_enable = true
    >
        requires SchedulerQueueable<Queue, TaskRawPtr>
    class InjectionQueue {
    private:
        using _OverflowTaskQueueT = std::conditional_t<overflow_enable, OverflowTaskQueue, DisabledOverflowQueue>;

        Queue _queue;
        [[no_unique_address]] _OverflowTaskQueueT _overflowQueue;

    public:
        explicit InjectionQueue(size_t capacity = 1024) : _queue(capacity) {}


        bool try_push(TaskRawPtr task) {
            if (_queue.try_push(task)) return true;

            if constexpr(overflow_enable)
                return _overflowQueue.try_push(task);

            return false;
        }

        bool try_pop(TaskRawPtr& out) {
            if (_queue.try_pop(out)) return true;

            if constexpr (overflow_enable)
                return _overflowQueue.try_pop(out);
            return false;
        }

        size_t pop_bulk(std::span<TaskRawPtr> output) {
            if constexpr (bulk_enable) {
                if (const size_t n = _queue.pop_bulk(output); n > 0) return n;

                if constexpr(overflow_enable)
                    return _overflowQueue.pop_bulk(output);
                return 0;
            }else {
                return try_pop(output[0]) ? 1 : 0;
            }
        }
    };

    template<Policiable Policy>
    class SchedulerPolicy {
    private:
        using _LoggerT = std::conditional_t<Policy::logging_enable, Logger&, DisabledLogger>;

        SchedulerConfiguration& _config;
        std::vector<WorkerOwnerPtr<Policy>>& _workers;

        InjectionQueue<typename Policy::InjectionQueueT> _injectionQueue{Policy::injection_queue_capacity};

        [[no_unique_address]] _LoggerT _logger;

        WorkerExecutionContext& _context;

        size_t refill_from_global(TaskRawPtr& out, WorkerTaskQueue& _deque);
        size_t batch_steal_from_worker(TaskRawPtr& out, Worker<Policy>& thief, Worker<Policy>& victim);
        void inject(TaskRawPtr task);

    public:

        explicit SchedulerPolicy(
            std::vector<WorkerOwnerPtr<Policy>>& _workers,
            SchedulerConfiguration& config,
            WorkerExecutionContext& context,
            _LoggerT logger
            ) noexcept;


        ///> try to steal a task or tasks (depending on Policy) from amongst the rest of workers.
        size_t try_steal_from_workers(TaskRawPtr& out, Worker<Policy>& thief);

        ///> first, try pop a task from _deque, if it's possible.
        ///> otherwise, try to find a task from the global injection queue.
        bool try_find_task(TaskRawPtr& out, WorkerTaskQueue& _deque);

        ///> enqueue a task into the local deque or the global injection queue.
        void enqueue_ready(TaskRawPtr task);

        [[deprecated("recommend to use logger in its member")]]
        Logger& spdlog_for_caller();

        [[nodiscard]] Logger& logger() const noexcept { return _logger; }
    };
}
#include "schedulerpolicy.tpp"

#endif //CONCAL_SCHEDULERPOLICY_H
