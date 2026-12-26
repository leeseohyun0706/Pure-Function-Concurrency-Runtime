
#ifndef CONCAL_POLICY_CONFIGURATION_H
#define CONCAL_POLICY_CONFIGURATION_H

#include <pure/core/aliases.h++>

#include <pure/metrics/instrumentation_clock.h++>
#include <pure/metrics/task_id_sampling.h++>
#include <pure/metrics/log_linear_histogram.h++>
#include <pure/worker/sequential_selection.h++>
#include <pure/worker/random_start_selection.h++>

#include <pure/detail/allocator.h++>

namespace arcrill {
  /**
   * @brief represent a compile-time configurable policy that can be generalized through template argument.
   */
  struct PolicyConfiguration {
    /**
     * Bounded injection queue type for scheduler's task injection.
     */
    using InjectionQueueT = FixedMutexTaskQueue;

    /**
     * A custom allocator to manage memory allocation and deallocation for creating new tasks.
     */
    using TaskAllocatorT = DefaultAllocator;

    static constexpr auto idle_strategy = IdleStrategy::Park;
    static constexpr auto stealing_mode = StealingMode::Bulk;
    static constexpr auto refill_mode = RefillMode::Bulk;
    static constexpr auto shutdown_mode = ShutdownMode::Drain;

    /**
     * Compile-time availability options for instrumentation.
     */
    static constexpr auto logging_enable = true;
    static constexpr auto tracing_enable = true;
    static constexpr auto stats_enable = true;
    static constexpr auto latency_enable = true;

    using LatencySamplerT = TaskIdSampling<1>;
    using LatencyHistogramT = LogLinearHistogram<6>;
    using LatencyClockT = InstrumentationClock;

    using VictimSelectionT = SequentialSelection;

    static constexpr size_t injection_queue_capacity = 64 * 1024;

    static constexpr auto injection_queue_overflow_enable = true;
  };
}

#endif //CONCAL_POLICY_CONFIGURATION_H
