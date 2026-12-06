
#ifndef CONCAL_SCHEDULERPOLICY_H
#define CONCAL_SCHEDULERPOLICY_H

// #include "runtime/worker.h++"
#include "pure/task.h++"
#include "concurrency/chase_lev_deque.h++"
#include "concurrency/mpmc_queue.h++"
#include <pure/configuration.h++>
#include <spdlog/spdlog.h>
#include <span>
#include <pure/aliases.h++>

class Worker;
class WorkerSignal;
class SchedulerStats;

using MPMCTaskQueue = MPMCQueue<TaskRawPtr>;


template<typename QueueT = MPMCTaskQueue>
    requires requires(QueueT queue, TaskRawPtr raw)
{
    queue.try_push(raw),
    queue.try_pop(raw);
}
class InjectionQueue {
private:
    MPMCTaskQueue _queue;

public:
    explicit InjectionQueue(size_t capacity) : _queue(capacity) {}


    bool try_push(Task* task) {
        return _queue.try_push(task);
    }

    TaskRawPtr try_pop() {
        Task* task = nullptr;
        return _queue.try_pop(task) ? task : nullptr;
    }

    size_t pop_bulk(std::span<TaskRawPtr> output) { return _queue.pop_bulk(output); }
};

class SchedulerPolicy {
private:

    SchedulerConfiguration& _config;
    std::vector<std::unique_ptr<Worker>>& _workers;

    InjectionQueue<MPMCTaskQueue> _injectionQueue;
    spdlog::logger& _spdlogger;
    SchedulerStats& _stats;
    WorkerSignal& _signal;
    size_t transfer_batch(WorkerTaskQueue& _deque);
    TaskRawPtr refill_from_global(WorkerTaskQueue& _deque);
    size_t batch_steal_from_worker(TaskRawPtr& out, WorkerTaskQueue& thief, WorkerTaskQueue& victim);

public:
    explicit SchedulerPolicy(std::vector<std::unique_ptr<Worker>>& _workers, spdlog::logger& logger, SchedulerStats& stats, SchedulerConfiguration& config, WorkerSignal& signal);

    // Note that try_pop and try_steal depends on scheduler policy, separated from Scheduler itself (in order to compare and benchmark in the same scheduler).
    // In addition, these two functions return TaskOwnerPtr.
    size_t try_steal_from_workers(TaskRawPtr& out, Worker& thief);
    TaskRawPtr try_find_task(WorkerTaskQueue& _deque);

    void inject(Task* task);

    void enqueue_ready(Task* task);

    // Helper function to get spdlog (if the function is called by global, returns scheduler's spdlogger).
    [[deprecated("recommend to use logger in its member")]]
    spdlog::logger& spdlog_for_caller();

    spdlog::logger& spdlogger() { return _spdlogger; }
};
#endif //CONCAL_SCHEDULERPOLICY_H
