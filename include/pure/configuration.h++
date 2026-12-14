#ifndef CONCAL_CONFIGURATION_H
#define CONCAL_CONFIGURATION_H
#include <envcfg/envcfg.h++>
#include <iostream>
#include <thread>
#include <unordered_map>

#include "aliases.h++"

template <typename T> std::optional<T> from_string(const std::string_view &str);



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


struct WorkerConfiguration {
  uint32_t initial_deque_capacity = 32;
  IdleStrategy idle = IdleStrategy::Park;
  uint32_t spin_before_park = 0; // Only used for SpinThenPark
};

// Configuration for Scheduler
struct SchedulerConfiguration {

  enum class ShutdownMode {
    Drain, // Wait until all tasks completed.
    Cancel
  };

  ShutdownMode shutdown_mode{ShutdownMode::Drain};

  uint32_t worker_size = std::max(
      1u, std::thread::hardware_concurrency()); // Thread size in current


  // bool work_stealing = true;
  bool bulk_transfer = true;
  uint32_t global_queue_batch_size = 8;

  // bool bulk_stealing = true;
  uint32_t bulk_stealing_batch_size = 8;

  WorkerConfiguration worker{};
};

struct TaskConfiguration {};

struct TracingConfiguration {
  bool enable = true;
  uint32_t buffer_size = 4096 * 10;
};


struct LoggingConfiguration {
  // Copy from spdlog::level::level_enum structure
  enum class Level { Trace, Debug, Info, Warn, Error, Critical, Off };

  bool enable = true;

  Level level = Level::Info;
  Level flush_on = Level::Warn;

  bool console = false;
};


// Compile-time policy-based configuration
struct PolicyConfiguration {
  using InjectionQueueT = FixedMutexTaskQueue;

  static constexpr auto idle_strategy = IdleStrategy::Park;
  static constexpr auto stealing_mode = StealingMode::Bulk;
  static constexpr auto refill_mode = RefillMode::Bulk;

  static constexpr auto logging_enable = true;
  static constexpr auto tracing_enable = true;
  static constexpr auto stats_enable = true;
};


template<> struct envcfg::Binding<LoggingConfiguration> {
  using T = LoggingConfiguration;

  static constexpr auto fields = std::make_tuple(
    Field(&T::enable, "FFF_LOGGING_ENABLE"),
    Field(&T::level, "FFF_LOGGING_LEVEL"),
    Field(&T::flush_on, "FFF_LOGGING_FLUSH_LEVEL"),
    Field(&T::console, "FFF_LOGGING_CONSOLE_ENABLE")
  );
};

template <> struct envcfg::Binding<WorkerConfiguration> {
  using T = WorkerConfiguration;

  static constexpr auto fields = std::make_tuple(
      Field(&T::initial_deque_capacity, "FFF_WORKER_INITIAL_DEQUE_CAPACITY"),
      Field(&T::idle, "FFF_WORKER_IDLE_STRATEGY"),
      Field(&T::spin_before_park, "FFF_SPIN_BEFORE_PARK"));
};

template <> struct envcfg::Binding<SchedulerConfiguration> {
  using T = SchedulerConfiguration;

  static constexpr auto fields = std::make_tuple(
      Field(&T::shutdown_mode, "FFF_SCHEDULER_SHUTDOWN_MODE"),
      Field(&T::worker_size, "FFF_WORKER_SIZE"),
      Field(&T::bulk_transfer, "FFF_BULK_TRANSFER_ENABLE"),
      Field(&T::global_queue_batch_size, "FFF_GLOBAL_DEQUE_BATCH_SIZE"));
};

template <> struct envcfg::Binding<TracingConfiguration> {
  using T = TracingConfiguration;

  static constexpr auto fields =
      std::make_tuple(Field(&T::buffer_size, "FFF_TRACING_BUFFER_SIZE"),
                      Field(&T::enable, "FFF_TRACING_ENABLE"));
};


// each Runtime owns its RuntimeConfiguration
struct RuntimeConfiguration {
  SchedulerConfiguration scheduler;
  TracingConfiguration tracing;
  LoggingConfiguration logging;

  static RuntimeConfiguration load_from_env() {
    RuntimeConfiguration config;

    config.scheduler = envcfg::load<SchedulerConfiguration>();
    config.scheduler.worker = envcfg::load<WorkerConfiguration>();
    config.tracing = envcfg::load<TracingConfiguration>();
    config.logging = envcfg::load<LoggingConfiguration>();
    return config;
  }
};

template <>
inline std::optional<LoggingConfiguration::Level>
from_string(const std::string_view &str) {
  static const std::unordered_map<std::string_view, LoggingConfiguration::Level>
      Entries = {{"trace", LoggingConfiguration::Level::Trace},
                 {"debug", LoggingConfiguration::Level::Debug},
                 {"info", LoggingConfiguration::Level::Info},
                 {"warn", LoggingConfiguration::Level::Warn},
                 {"error", LoggingConfiguration::Level::Error},
                 {"critical", LoggingConfiguration::Level::Critical},
                 {"off", LoggingConfiguration::Level::Off}};
  return Entries.contains(str) ? Entries.at(str)
                                : std::optional<LoggingConfiguration::Level>{};
}

template <>
inline std::optional<SchedulerConfiguration::ShutdownMode>
from_string(const std::string_view &str) {
  static const std::unordered_map<std::string_view,
                                  SchedulerConfiguration::ShutdownMode>
      Entries = {{"drain", SchedulerConfiguration::ShutdownMode::Drain},
                 {"cancel", SchedulerConfiguration::ShutdownMode::Cancel}};

  return Entries.contains(str)
             ? Entries.at(str)
             : std::optional<SchedulerConfiguration::ShutdownMode>{};
}

template <>
inline std::optional<IdleStrategy>
from_string(const std::string_view &str) {
  static const std::unordered_map<std::string_view,
                                  ::IdleStrategy>
      Entries = {
          {"park", ::IdleStrategy::Park},
          {"spin_then_park", ::IdleStrategy::SpinThenPark},
          {"yield", ::IdleStrategy::Yield},
  };
  return Entries.contains(str)
             ? Entries.at(str)
             : std::optional<::IdleStrategy>{};
}

template<>
inline std::optional<StealingMode> from_string(const std::string_view& str) {
  static const std::unordered_map<std::string_view, StealingMode> Entries = {
    {"disable", StealingMode::Disabled},
  {"single", StealingMode::Single},
    {"bulk", StealingMode::Bulk}
  };

  return Entries.contains(str)
             ? Entries.at(str)
             : std::optional<::StealingMode>{};
}

template<>
inline std::optional<RefillMode> from_string(const std::string_view& str) {
  static const std::unordered_map<std::string_view, RefillMode> Entries = {
    {"bulk", RefillMode::Bulk},
  {"single", RefillMode::Single},
  };

  return Entries.contains(str)
             ? Entries.at(str)
             : std::optional<RefillMode>{};
}

namespace envcfg {
template <> struct Parser<LoggingConfiguration::Level> {
  static LoggingConfiguration::Level parse(std::string_view str) {
    auto r = from_string<LoggingConfiguration::Level>(str);
    if (!r)
      throw std::invalid_argument("Invalid Logging Level");
    return r.value();
  }
};


  template <> struct Parser<StealingMode> {
    static StealingMode parse(std::string_view str) {
      auto r = from_string<StealingMode>(str);
      if (!r)
        throw std::invalid_argument("Invalid Logging Level");
      return r.value();
    }
  };
  template <> struct Parser<RefillMode> {
    static RefillMode parse(std::string_view str) {
      auto r = from_string<RefillMode>(str);
      if (!r)
        throw std::invalid_argument("Invalid Logging Level");
      return r.value();
    }
  };

template <> struct Parser<SchedulerConfiguration::ShutdownMode> {
  static SchedulerConfiguration::ShutdownMode parse(std::string_view str) {
    auto r = from_string<SchedulerConfiguration::ShutdownMode>(str);
    if (!r)
      throw std::invalid_argument("Invalid Shutdown Mode");
    return r.value();
  }
};

template <> struct Parser<IdleStrategy> {
  static IdleStrategy parse(std::string_view str) {
    auto r = from_string<IdleStrategy>(str);
    if (!r)
      throw std::invalid_argument("Invalid Idle Strategy");
    return r.value();
  }
};
} // namespace envcfg

#endif // CONCAL_CONFIGURATION_H
