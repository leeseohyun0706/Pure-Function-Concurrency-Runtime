
#ifndef CONCAL_LOGGER_H
#define CONCAL_LOGGER_H
#include <pure/core/id.h++>
#include <pure/core/configuration.h++>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <string>


inline spdlog::level::level_enum to_spdlog_level(const arcrill::LoggingConfiguration::Level& level) {
    switch (level) {
        case arcrill::LoggingConfiguration::Level::Trace:
            return spdlog::level::trace;
        case arcrill::LoggingConfiguration::Level::Debug:
            return spdlog::level::debug;
        case arcrill::LoggingConfiguration::Level::Info:
            return spdlog::level::info;
        case arcrill::LoggingConfiguration::Level::Warn:
            return spdlog::level::warn;
        case arcrill::LoggingConfiguration::Level::Error:
            return spdlog::level::err;
        case arcrill::LoggingConfiguration::Level::Critical:
            return spdlog::level::critical;
        case arcrill::LoggingConfiguration::Level::Off:
            return spdlog::level::off;
        default:
            return spdlog::level::off;
    }
}

namespace arcrill {
    class DisabledLoggingContext {
    public:
        explicit DisabledLoggingContext(const LoggingConfiguration&) {}
        static DisabledLogger make(const std::string_view&) { return {}; }
    };

    class LoggingContext {
    private:
        std::vector<spdlog::sink_ptr> _sinks;
        std::vector<std::shared_ptr<spdlog::logger>> _all; // IDK why a multi-sink example in spdlog github document used std::shared_ptr instead of unique_ptr.
        LoggingConfiguration _config;

        std::string _prefix;

    public:
        explicit LoggingContext(const LoggingConfiguration& config)
            : _config(config)
        {
            if (_config.console)
                _sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
            for (auto& s : _sinks)
                s->set_pattern(
                    "[%H:%M:%S.%f] [%^%l%$] [%n] [tid %t] %v"
                    );
        }

        Logger& make(const std::string_view& name) {
            auto l = std::make_shared<spdlog::logger>(
                _prefix + std::string(name),
                _sinks.begin(), _sinks.end()
            );

            l->set_level(_config.enable ? to_spdlog_level(_config.level) : spdlog::level::off);
            l->flush_on(_config.enable ?  to_spdlog_level(_config.flush_on) : spdlog::level::off);
            _all.push_back(l);
            return *l;
        }

        void flush() const;
    };

    inline void LoggingContext::flush() const {
        for (auto& s : _sinks) {
            s->flush();
        }
    }
}

#endif //CONCAL_LOGGER_H
