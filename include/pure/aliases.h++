
#ifndef CONCAL_ALIASES_H
#define CONCAL_ALIASES_H
#include <pure/defines.h++>
#include <memory>
#include <span>

#include <spdlog/spdlog.h>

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


// For MutexQueue and MPMCQueue
template<typename QueueT, typename T>
concept SchedulerQueueable = requires(QueueT queue, const T& data, T& out, std::span<T> out_span)
{
  { queue.try_pop(out) } -> std::same_as<bool>;
  { queue.try_push(data) } -> std::same_as<bool>;
  { queue.pop_bulk(out_span) } -> std::integral;
};


enum class IdleStrategy {
  Park,         // default
  SpinThenPark, // spin before park
  Yield,        // use Thread Yield (For special purposes)
};

enum class StealingMode {
  Disabled,
  Single,
  Bulk
};

enum class RefillMode {
  Single,
  Bulk
};

enum class ShutdownMode {
  Drain, // Wait until all tasks completed.
  Cancel
};


template<typename Policy>
concept Policiable = requires
{
  typename Policy::InjectionQueueT;
  typename Policy::TaskAllocatorT;

  typename std::integral_constant<IdleStrategy, Policy::idle_strategy>;
  typename std::integral_constant<ShutdownMode, Policy::shutdown_mode>;
  typename std::integral_constant<RefillMode, Policy::refill_mode>;
  typename std::integral_constant<StealingMode, Policy::stealing_mode>;

  // Whereas these enable options can be controlled by LoggingConfiguration basically given by environment variables,
  // those constraints remove compile-time codes operating logging, stats, and tracing.
  typename std::integral_constant<bool, Policy::logging_enable>;
  typename std::integral_constant<bool, Policy::stats_enable>;
  typename std::integral_constant<bool, Policy::tracing_enable>;

  typename std::integral_constant<unsigned, Policy::injection_queue_capacity>;
};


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

#endif //CONCAL_ALIASES_H
