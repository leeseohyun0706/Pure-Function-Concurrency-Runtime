
#ifndef CONCAL_ALIASES_H
#define CONCAL_ALIASES_H
#include <cstddef>
#include <memory>
#include <new>
#include <span>

#define FFF_DEFAULT_CACHE_LINE std::hardware_destructive_interference_size

class Task;

class Worker;

template<typename T, size_t Alignment>
class ChaseLevDeque;
template<typename T, size_t Alignment>
class MutexQueue;
template<typename T, size_t Alignment>
class MPMCQueue;


using TaskRawPtr = Task*;
using TaskOwnerPtr = std::unique_ptr<Task>;

using WorkerTaskQueue = ChaseLevDeque<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;
using MPMCTaskQueue = MPMCQueue<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;
using MutexTaskQueue = MutexQueue<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;

using WorkerOwnerPtr = std::unique_ptr<Worker>;


// For MutexQueue and MPMCQueue
template<typename QueueT, typename T>
concept SchedulerQueueable = requires(QueueT queue, const T& data, T& out, std::span<T> out_span)
{
  { queue.try_pop(out) } -> std::same_as<bool>;
  { queue.try_push(data) } -> std::same_as<bool>;
  { queue.pop_bulk(out_span) } -> std::integral;
};


struct WorkerExecutionContext;

class WorkerSignal;
class SchedulerStats;


enum class StealingMode {
  Disabled,
  Single,
  Bulk
};


#endif //CONCAL_ALIASES_H
