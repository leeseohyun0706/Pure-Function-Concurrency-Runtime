
#ifndef CONCAL_SCHEDULERPOLICY_H
#define CONCAL_SCHEDULERPOLICY_H

#include <pure/task.h++>
#include <pure/configuration.h++>
#include <spdlog/spdlog.h>
#include <span>
#include <pure/aliases.h++>

#include "concurrency/mpmc_queue.h++"
#include "concurrency/mutex_queue.h++"

struct Empty_ {};

template<
    typename Queue = MPMCTaskQueue,
    bool bulk_enable = true,
    bool overflow_enable = true
>
    requires SchedulerQueueable<Queue, TaskRawPtr>
class InjectionQueue {
private:
    Queue _queue;

    [[no_unique_address]] std::conditional_t<overflow_enable, OverflowTaskQueue, Empty_> _overflowQueue;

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

template<typename Policy>
class SchedulerPolicy {
private:

    SchedulerConfiguration& _config;
    std::vector<WorkerOwnerPtr<Policy>>& _workers;

    InjectionQueue<typename Policy::InjectionQueueT> _injectionQueue{64 * 1024};


    spdlog::logger& _spdlogger;

    WorkerExecutionContext& _context;

    size_t refill_from_global(TaskRawPtr& out, WorkerTaskQueue& _deque);
    size_t batch_steal_from_worker(TaskRawPtr& out, WorkerTaskQueue& thief, WorkerTaskQueue& victim);

public:



    explicit SchedulerPolicy(
        std::vector<WorkerOwnerPtr<Policy>>& _workers,
        SchedulerConfiguration& config,
        WorkerExecutionContext& context,
        spdlog::logger& logger
        ) noexcept;

    // Note that try_pop and try_steal depends on scheduler policy, separated from Scheduler itself (in order to compare and benchmark in the same scheduler).
    size_t try_steal_from_workers(TaskRawPtr& out, Worker<Policy>& thief);

    bool try_find_task(TaskRawPtr& out, WorkerTaskQueue& _deque);

    void inject(TaskRawPtr task);

    void enqueue_ready(TaskRawPtr task);

    // Helper function to get spdlog (if the function is called by global, returns scheduler's spdlogger).
    [[deprecated("recommend to use logger in its member")]]
    spdlog::logger& spdlog_for_caller();

    spdlog::logger& spdlogger() { return _spdlogger; }
};

#include "schedulerpolicy.tpp"

#endif //CONCAL_SCHEDULERPOLICY_H
