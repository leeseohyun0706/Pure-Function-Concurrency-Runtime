
#ifndef CONCAL_ALIASES_H
#define CONCAL_ALIASES_H
#include <cstddef>
#include <memory>
#include <new>
#include <span>

#include <spdlog/spdlog.h>

// #include "configuration.h++"

#define FFF_DEFAULT_CACHE_LINE std::hardware_destructive_interference_size

class Task;


template<typename T, size_t Alignment>
class ChaseLevDeque;
template<typename T, size_t Alignment>
class FixedMutexQueue;
template<typename T, size_t Alignment>
class DynamicMutexQueue;
template<typename T, size_t Alignment>
class MPMCQueue;


using TaskRawPtr = Task*;
using TaskOwnerPtr = std::unique_ptr<Task>;


using WorkerTaskQueue = ChaseLevDeque<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;
using MPMCTaskQueue = MPMCQueue<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;

using FixedMutexTaskQueue = FixedMutexQueue<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;
using OverflowTaskQueue = DynamicMutexQueue<TaskRawPtr, FFF_DEFAULT_CACHE_LINE>;


// For MutexQueue and MPMCQueue
template<typename QueueT, typename T>
concept SchedulerQueueable = requires(QueueT queue, const T& data, T& out, std::span<T> out_span)
{
  { queue.try_pop(out) } -> std::same_as<bool>;
  { queue.try_push(data) } -> std::same_as<bool>;
  { queue.pop_bulk(out_span) } -> std::integral;
};


template<typename Policy>
concept Policiable = requires
{
  typename Policy::InjectionQueueT;

  { Policy::stealing_mode };
  { Policy::refill_mode };

  // Whereas these enable options can be controlled by LoggingConfiguration basically given by environment variables,
  // those constraints remove compile-time codes operating logging, stats, and tracing.
  { Policy::logging_enable } -> std::same_as<const bool&>;
  { Policy::stats_enable } -> std::same_as<const bool&>;
  { Policy::tracing_enable } -> std::same_as<const bool&>;
};


using Logger = class spdlog::logger;


template<Policiable Policy>
class Worker;

template<Policiable Policy>
class Scheduler;
template<Policiable Policy>
class SchedulerPolicy;

struct WorkerExecutionContext;
class WorkerSignal;
class SchedulerStats;

template<typename Policy>
using WorkerOwnerPtr = std::unique_ptr<Worker<Policy>>;

#endif //CONCAL_ALIASES_H
