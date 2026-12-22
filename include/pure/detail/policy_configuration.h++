
#ifndef CONCAL_POLICY_CONFIGURATION_H
#define CONCAL_POLICY_CONFIGURATION_H

#include <pure/aliases.h++>

#include <pure/metrics/instrumentation_clock.h++>
#include <pure/metrics/task_id_sampling.h++>
#include <pure/metrics/log_linear_histogram.h++>
#include "allocator.h++"


// Compile-time policy-based configuration
struct PolicyConfiguration {

  using InjectionQueueT = FixedMutexTaskQueue;
  using TaskAllocatorT = DefaultAllocator;

  static constexpr auto idle_strategy = IdleStrategy::Park;
  static constexpr auto stealing_mode = StealingMode::Bulk;
  static constexpr auto refill_mode = RefillMode::Bulk;
  static constexpr auto shutdown_mode = ShutdownMode::Drain;

  static constexpr auto logging_enable = true;
  static constexpr auto tracing_enable = true;
  static constexpr auto stats_enable = true;
  static constexpr auto latency_enable = true;

  using LatencySamplerT = TaskIdSampling<1>;
  using LatencyHistogramT = LogLinearHistogram<6>;
  using LatencyClockT = InstrumentationClock;

  static constexpr size_t injection_queue_capacity = 64 * 1024;
};


#endif //CONCAL_POLICY_CONFIGURATION_H
