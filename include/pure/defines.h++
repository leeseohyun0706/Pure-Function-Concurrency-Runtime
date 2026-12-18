
#ifndef CONCAL_DEFINES_H
#define CONCAL_DEFINES_H

#include <new>

constexpr auto kHardwareCacheLine = std::hardware_destructive_interference_size;

struct DisabledLogger {};

#define FFF_LOGGING_ENABLE 1

#define FFF_STATS_BY_POLICY(...) if constexpr (Policy::stats_enable) { __VA_ARGS__ }
#define FFF_LOGGING_BY_POLICY(...) if constexpr (Policy::logging_enable) { __VA_ARGS__ }
#define FFF_TRACING_BY_POLICY(...) if constexpr (Policy::tracing_enable) { __VA_ARGS__ }

#if FFF_LOGGING_ENABLE

#define FFF_LOG_TRACE(logger, ...) \
SPDLOG_LOGGER_TRACE(&(logger), __VA_ARGS__)

#define FFF_LOG_DEBUG(logger, ...) \
SPDLOG_LOGGER_DEBUG(&(logger), __VA_ARGS__)

#define FFF_LOG_INFO(logger, ...) \
SPDLOG_LOGGER_INFO(&(logger), __VA_ARGS__)

#define FFF_LOG_WARN(logger, ...) \
SPDLOG_LOGGER_WARN(&(logger), __VA_ARGS__)

#define FFF_LOG_ERROR(logger, ...) \
SPDLOG_LOGGER_ERROR(&(logger), __VA_ARGS__)

#define FFF_LOG_CRITICAL(logger, ...) \
SPDLOG_LOGGER_CRITICAL(&(logger), __VA_ARGS__)

#else

#define FFF_LOG_TRACE(...) ((void)0)
#define FFF_LOG_DEBUG(...) ((void)0)
#define FFF_LOG_INFO(...) ((void)0)
#define FFF_LOG_WARN(...) ((void)0)
#define FFF_LOG_ERROR(...) ((void)0)
#define FFF_LOG_CRITICAL(...) ((void)0)

#endif

#endif //CONCAL_DEFINES_H
