
#ifndef CONCAL_SCHEDULERPOLICY_H
#define CONCAL_SCHEDULERPOLICY_H

#include <pure/task.h++>
#include "concurrency/mpmc_queue.h++"
#include <pure/configuration.h++>
#include <spdlog/spdlog.h>
#include <span>
#include <pure/aliases.h++>

#include "concurrency/mutex_queue.h++"

class Worker;
class WorkerSignal;
class SchedulerStats;


template<
    typename Queue = MPMCTaskQueue,
    bool bulk_enable = true
>
    requires SchedulerQueueable<Queue, TaskRawPtr>
class InjectionQueue {
private:
    Queue _queue;

public:
    explicit InjectionQueue(size_t capacity = 1024) : _queue(capacity) {}


    bool try_push(TaskRawPtr task) {
        return _queue.try_push(task);
    }

    bool try_pop(TaskRawPtr& out) {
        return _queue.try_pop(out);
    }

    size_t pop_bulk(std::span<TaskRawPtr> output) {
        if constexpr (bulk_enable) {
            return _queue.pop_bulk(output);
        }else {
            return try_pop(output[0]) ? 1 : 0;
        }
    }
};

class SchedulerPolicy {
private:

    SchedulerConfiguration& _config;
    std::vector<WorkerOwnerPtr>& _workers;

    InjectionQueue<MutexTaskQueue> _injectionQueue;


    spdlog::logger& _spdlogger;
    SchedulerStats& _stats;
    WorkerSignal& _signal;

    size_t refill_from_global(TaskRawPtr& out, WorkerTaskQueue& _deque);
    size_t batch_steal_from_worker(TaskRawPtr& out, WorkerTaskQueue& thief, WorkerTaskQueue& victim);

public:
    explicit SchedulerPolicy(std::vector<WorkerOwnerPtr>& _workers, spdlog::logger& logger, SchedulerStats& stats, SchedulerConfiguration& config, WorkerSignal& signal);

    // Note that try_pop and try_steal depends on scheduler policy, separated from Scheduler itself (in order to compare and benchmark in the same scheduler).
    // In addition, these two functions return TaskOwnerPtr.
    size_t try_steal_from_workers(TaskRawPtr& out, Worker& thief);
    TaskRawPtr try_find_task(WorkerTaskQueue& _deque);

    void inject(TaskRawPtr task);

    void enqueue_ready(TaskRawPtr task);

    // Helper function to get spdlog (if the function is called by global, returns scheduler's spdlogger).
    [[deprecated("recommend to use logger in its member")]]
    spdlog::logger& spdlog_for_caller();

    spdlog::logger& spdlogger() { return _spdlogger; }
};
#endif //CONCAL_SCHEDULERPOLICY_H
