
#ifndef CONCAL_ALIASES_H
#define CONCAL_ALIASES_H
#include <pure/core/defines.h++>
#include <pure/core/concepts.h++>

#include <memory>
#include <spdlog/spdlog.h>

namespace arcrill {
    template<typename T, size_t Alignment>
    class ChaseLevDeque;
    template<typename T, size_t Alignment>
    class FixedMutexQueue;
    template<typename T, size_t Alignment>
    class DynamicMutexQueue;
    template<typename T, size_t Alignment>
    class MPMCQueue;

    class Task;
    using TaskRawPtr = Task*;

    template<typename Allocator>
    struct TaskDeleter;

    template<typename Allocator>
    using TaskOwnerPtr = std::unique_ptr<Task, TaskDeleter<Allocator>>;

    using WorkerTaskQueue = ChaseLevDeque<TaskRawPtr, kHardwareCacheLine>;
    using MPMCTaskQueue = MPMCQueue<TaskRawPtr, kHardwareCacheLine>;

    using FixedMutexTaskQueue = FixedMutexQueue<TaskRawPtr, kHardwareCacheLine>;
    using OverflowTaskQueue = DynamicMutexQueue<TaskRawPtr, kHardwareCacheLine>;


    using Logger = spdlog::logger;

    template<Policiable Policy>
    class Worker;
    template<Policiable Policy>
    class Scheduler;
    template<Policiable Policy>
    class SchedulerPolicy;

    struct WorkerExecutionContext;
    class WorkerSignal;
    class SchedulerStats;

    template<Policiable Policy>
    using WorkerOwnerPtr = std::unique_ptr<Worker<Policy>>;
}
#endif //CONCAL_ALIASES_H
