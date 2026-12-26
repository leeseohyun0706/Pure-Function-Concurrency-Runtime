#pragma once

#include "scheduler.h++"
#include <pure/worker/worker.h++>
#include <spdlog/stopwatch.h>
#include <pure/logging/logger.h++>
#include "tracing/trace_exporter.h++"

namespace arcrill {
    template<Policiable Policy>
    void Scheduler<Policy>::exportTrace(std::ostream &out) {
        if constexpr (Policy::tracing_enable) {
            if (_executionContext.control.state() != SchedulerState::Stopped)
                throw std::logic_error("exportTrace() is only available when a scheduler is stopped");

            PerfettoTraceExporter exporter;
            std::vector<TraceEvent> events;
            for (auto& worker : _workers) {
                for (auto& event: worker->records())
                    events.push_back(event);
            }
            exporter.exportTrace(std::span<const TraceEvent>(events), out);
        }
    }

    template<Policiable Policy>
    void Scheduler<Policy>::seal(TaskRawPtr& task) {
        task->seal<Policy>(_policy);
    }

    template<Policiable Policy>
    RuntimeLatencySnapshot Scheduler<Policy>::latency_snapshot() const requires (Policy::latency_enable) {
        if (_executionContext.control.state() != SchedulerState::Stopped) {
            throw std::logic_error(
                "Latency can only be collected after shutdown"
            );
        }

        typename Policy::LatencyHistogramT global{};
        RuntimeLatencySnapshot result;

        result.workers.reserve(_workers.size());

        for (const auto& worker : _workers) {
            const auto& local = worker->scheduling_latency();

            global.merge(local);

            result.workers.push_back({
                .workerId = worker->workerId(),
                .scheduling = summarize_latency(local)
            });

        }
        result.scheduling_total = summarize_latency(global);
        return result;
    }

    template<Policiable Policy>
    RuntimeStatsSnapshot Scheduler<Policy>::stats_snapshot() const requires(Policy::stats_enable) {
        if (_executionContext.control.state() != SchedulerState::Stopped)
            throw std::logic_error("Stats can only be collected after shutdown");

        RuntimeStatsSnapshot result{};

        // result.scheduler = _executionContext.stats.snapshot();
        result.workers.reserve(_workers.size());

        for (const auto& worker : _workers) {
            const auto stat = worker->stats();
            result.total.merge(stat);
            result.workers.push_back(stat);
        }
        return result;
    }


    template<Policiable Policy>
    void Scheduler<Policy>::start() {
        if (_executionContext.control.state() == SchedulerState::Running) {
            throw std::runtime_error("The scheduler is already started.");
        }

        for (auto& worker : _workers) {
            worker->start();
        }
        _executionContext.control.mark_started();
    }


    template<Policiable Policy>
    void Scheduler<Policy>::shutdown() {
        if (_executionContext.control.state() == SchedulerState::Stopped) {
            throw std::runtime_error("The scheduler is already stopped");
        }

        if constexpr (Policy::shutdown_mode == ShutdownMode::Drain) {
            if constexpr (Policy::logging_enable)
                FFF_LOG_INFO(_logger, "draining started");

            spdlog::stopwatch sw;

            _executionContext.control.wait_until_drained();

            if constexpr (Policy::logging_enable)
                FFF_LOG_INFO(_logger, "draining finished in {:.3}s", sw);
        }

        spdlog::stopwatch sw;
        stop_request();
        join_worker();

        if constexpr (Policy::logging_enable && Policy::stats_enable) {
            // const auto scheduler_stats = _executionContext.stats.snapshot();

            FFF_LOG_INFO(_logger, "shutdown in {:.3}s", sw);

            for (auto& w : _workers) {
                const auto s = w->stats();
                auto att = s.stealAttempts;
                auto ok = s.stealSuccesses;
                FFF_LOG_INFO(_logger, "worker {} : executed={} steals={}/{} ({:.1f}%) parks={}",
                    w->workerId(),
                    s.taskExecuted,
                    ok, att, att ? 100.0 * ok / att : 0.0,
                    s.parkedAttempts
                );
            }
        }

        _executionContext.control.mark_stopped();
    }


    template<Policiable Policy>
    void Scheduler<Policy>::stop_request() noexcept {
        for (auto& worker : _workers) {
            worker->stop_request();
        }
        _executionContext.signal.notify_all();
    }


    template<Policiable Policy>
    void Scheduler<Policy>::join_worker() const {
        for (auto& worker : _workers) {
            worker->join();
        }
    }

    template<Policiable Policy>
    Scheduler<Policy>::Scheduler(_LoggingContextT loggingContext, SchedulerConfiguration &config, TracingConfiguration& tracing, typename Policy::TaskAllocatorT& alloc)
        : _config(config),
        _loggingContext(loggingContext),
        _logger(loggingContext.make("runtime.scheduler")),
        _policy(_workers, _config, _executionContext, loggingContext.make("runtime.scheduler.policy")),
        _allocator(alloc)
    {

        auto origin = TraceRecorder::Clock::now();

        for (size_t i = 0; i < _config.worker_size; i++) {
            const auto& w_id = _workerIdGenerator.next();
            _workers.push_back(std::make_unique<Worker<Policy>>(
                w_id, _policy, origin,
                _loggingContext.make("runtime.scheduler.worker_" + std::to_string(w_id._value)),
                _config.worker, tracing, _executionContext, _allocator));
        }
    }

    template<Policiable Policy>
    Scheduler<Policy>::~Scheduler() {
        if (_executionContext.control.state() != SchedulerState::Stopped)
            shutdown();
    }
}