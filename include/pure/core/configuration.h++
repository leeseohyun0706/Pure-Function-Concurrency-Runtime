#ifndef CONCAL_CONFIGURATION_H
#define CONCAL_CONFIGURATION_H

#include <pure/core/aliases.h++>
#include <pure/core/policy_configuration.h++>
#include <envcfg/envcfg.h++>

template <typename T> std::optional<T> from_string(const std::string_view &str);

namespace arcrill {
  struct WorkerConfiguration {
    uint32_t initial_deque_capacity = 32;
    uint32_t spin_before_park = 16;
  };

  // Configuration for Scheduler
  struct SchedulerConfiguration {
    uint32_t worker_size = std::max(
        1u, std::thread::hardware_concurrency());

    uint32_t global_queue_batch_size = 8;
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
}

template<> struct envcfg::Binding<arcrill::LoggingConfiguration> {
  using T = arcrill::LoggingConfiguration;

  static constexpr auto fields = std::make_tuple(
    Field(&T::enable, "FFF_LOGGING_ENABLE"),
    Field(&T::level, "FFF_LOGGING_LEVEL"),
    Field(&T::flush_on, "FFF_LOGGING_FLUSH_LEVEL"),
    Field(&T::console, "FFF_LOGGING_CONSOLE_ENABLE")
  );
};

template <> struct envcfg::Binding<arcrill::WorkerConfiguration> {
  using T = arcrill::WorkerConfiguration;

  static constexpr auto fields = std::make_tuple(
      Field(&T::initial_deque_capacity, "FFF_WORKER_INITIAL_DEQUE_CAPACITY"),
      Field(&T::spin_before_park, "FFF_SPIN_BEFORE_PARK"));
};

template <> struct envcfg::Binding<arcrill::SchedulerConfiguration> {
  using T = arcrill::SchedulerConfiguration;

  static constexpr auto fields = std::make_tuple(
      Field(&T::worker_size, "FFF_WORKER_SIZE"),
      Field(&T::global_queue_batch_size, "FFF_GLOBAL_DEQUE_BATCH_SIZE"));
};

template <> struct envcfg::Binding<arcrill::TracingConfiguration> {
  using T = arcrill::TracingConfiguration;

  static constexpr auto fields =
      std::make_tuple(Field(&T::buffer_size, "FFF_TRACING_BUFFER_SIZE"),
                      Field(&T::enable, "FFF_TRACING_ENABLE"));
};

template <>
inline std::optional<arcrill::LoggingConfiguration::Level>
from_string(const std::string_view &str) {
  static const std::unordered_map<std::string_view, arcrill::LoggingConfiguration::Level>
      Entries = {{"trace", arcrill::LoggingConfiguration::Level::Trace},
                 {"debug", arcrill::LoggingConfiguration::Level::Debug},
                 {"info", arcrill::LoggingConfiguration::Level::Info},
                 {"warn", arcrill::LoggingConfiguration::Level::Warn},
                 {"error", arcrill::LoggingConfiguration::Level::Error},
                 {"critical", arcrill::LoggingConfiguration::Level::Critical},
                 {"off", arcrill::LoggingConfiguration::Level::Off}};
  return Entries.contains(str) ? Entries.at(str)
                                : std::optional<arcrill::LoggingConfiguration::Level>{};
}


template <> struct envcfg::Parser<arcrill::LoggingConfiguration::Level> {
  static arcrill::LoggingConfiguration::Level parse(std::string_view str) {
    auto r = from_string<arcrill::LoggingConfiguration::Level>(str);
    if (!r)
      throw std::invalid_argument("Invalid Logging Level");
    return r.value();
  }
};

#endif // CONCAL_CONFIGURATION_H
