
#ifndef CONCAL_POLICY_CONFIGURATION_H
#define CONCAL_POLICY_CONFIGURATION_H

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


// Compile-time policy-based configuration
struct PolicyConfiguration {

  using InjectionQueueT = FixedMutexTaskQueue;

  static constexpr auto idle_strategy = IdleStrategy::Park;
  static constexpr auto stealing_mode = StealingMode::Bulk;
  static constexpr auto refill_mode = RefillMode::Bulk;
  static constexpr auto shutdown_mode = ShutdownMode::Drain;

  static constexpr auto logging_enable = true;
  static constexpr auto tracing_enable = true;
  static constexpr auto stats_enable = true;

  static constexpr size_t injection_queue_capacity = 64 * 1024;
};


#endif //CONCAL_POLICY_CONFIGURATION_H
