#pragma once

#include <pure/runtime.h++>
#include <pure/scheduler/scheduler.h++>
#include <pure/core/defines.h++>

namespace arcrill {
    template<Policiable Policy>
    Runtime<Policy>::Runtime(const RuntimeConfiguration &config)
        : _runtimeConfig(config),
        _loggingContext(config.logging),
        _scheduler(_loggingContext, _runtimeConfig.scheduler, _runtimeConfig.tracing, _taskAllocator),
        _logger(_loggingContext.make("runtime"))
    {
    }

    template<Policiable Policy>
    void Runtime<Policy>::start()  {
        if constexpr (Policy::logging_enable) {
            const auto& s = _runtimeConfig.scheduler;
            FFF_LOG_INFO(_logger, "starting: workers={} stealing={} batch={} tracing={} (buf={})",
                       s.worker_size, Policy::stealing_mode != StealingMode::Disabled,
                       s.global_queue_batch_size,
                       _runtimeConfig.tracing.enable, _runtimeConfig.tracing.buffer_size);
        }
        _scheduler.start();
    }


    template<Policiable Policy>
    void Runtime<Policy>::shutdown() {
        _scheduler.shutdown();
        if constexpr (Policy::logging_enable)
            FFF_LOG_INFO(_logger, "safety-shutdown completed");
        if constexpr (Policy::logging_enable)
            _loggingContext.flush();
    }


    template<Policiable Policy>
    Runtime<Policy>::~Runtime() = default;

    template<Policiable Policy>
    void Runtime<Policy>::seal(TaskRawPtr &task) {
        _scheduler.seal(task);
    }

    template<Policiable Policy>
    void Runtime<Policy>::exportTrace(std::ostream &os) {
        if (_runtimeConfig.tracing.enable)
            _scheduler.exportTrace(os);
    }

    template<Policiable Policy>
    RuntimeStatsSnapshot Runtime<Policy>::stats_snapshot() const {
        return _scheduler.stats_snapshot();
    }

    template<Policiable Policy>
    RuntimeLatencySnapshot Runtime<Policy>::latency_snapshot() const requires(Policy::latency_enable) {
        return _scheduler.latency_snapshot();
    }

    template<Policiable Policy>
    void Runtime<Policy>::admit() noexcept {
        _scheduler.admit();
    }
}