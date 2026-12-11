
#include "scheduler.h++"
#include "runtime/worker.h++"
#include <spdlog/stopwatch.h>
#include <pure/logging/logger.h++>
#include "tracing/trace_exporter.h++"

void Scheduler::exportTrace(std::ostream &out) {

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

void Scheduler::seal(Task *task) {
    task->seal(_policy);
}

RuntimeStatsSnapshot Scheduler::stats_snapshot() const {
    if (_executionContext.control.state() != SchedulerState::Stopped)
        throw std::logic_error(
            "Stats can only be collected after shutdown"
        );

    RuntimeStatsSnapshot result;

    result.scheduler = _executionContext.stats.snapshot();
    result.workers.reserve(_workers.size());

    for (const auto& worker : _workers) {
        result.workers.push_back(worker->stats());
    }
    return result;
}


void Scheduler::start() {
    if (_executionContext.control.state() == SchedulerState::Running) {
        throw std::runtime_error("The scheduler is already started.");
    }
    for (auto& worker : _workers) {
        if (_config.work_stealing && _config.bulk_stealing)
            worker->start(StealingMode::Bulk);
        else if (_config.work_stealing)
            worker->start(StealingMode::Single);
        else
            worker->start(StealingMode::Disabled);
    }
    _executionContext.control.mark_started();
}

void Scheduler::shutdown() {
    if (_executionContext.control.state() == SchedulerState::Stopped) {
        throw std::runtime_error("The scheduler is already stopped");
    }

    if (_config.shutdown_mode == SchedulerConfiguration::ShutdownMode::Drain) {
        FFF_LOG_INFO(_logger, "draining started");

        spdlog::stopwatch sw;

        _executionContext.control.wait_until_drained();

        FFF_LOG_INFO(_logger, "draining finished in {:.3}s", sw);
    }

    spdlog::stopwatch sw;
    stop_request();
    join_worker();

    const auto scheduler_stats = _executionContext.stats.snapshot();

    FFF_LOG_INFO(_logger, "shutdown in {:.3}s    submitted={} completed={} skipped={} failed={}",
        sw,
        scheduler_stats.submitted,
        scheduler_stats.completed,
        scheduler_stats.skipped,
        scheduler_stats.failed
    );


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
    _executionContext.control.mark_stopped();
}

void Scheduler::stop_request()  {
    for (auto& worker : _workers) {
        worker->stop_request();
    }
    _executionContext.signal.notify_all();

}

void Scheduler::join_worker() const {
    for (auto& worker : _workers) {
        worker->join();
    }
}


Scheduler::Scheduler(LoggingContext &logContext, SchedulerConfiguration &config, TracingConfiguration& tracing)
    : _config(config),
    _logger(logContext.make("runtime.scheduler")),
    _policy(_workers, _config, _executionContext, logContext.make("runtime.scheduler.policy")),
    _loggingContext(logContext)
    {

    auto origin = TraceRecorder::Clock::now();

    for (size_t i = 0; i < _config.worker_size; i++) {
        const auto& w_id = _workerIdGenerator.next();
        _workers.push_back(std::make_unique<Worker>(
            w_id, _policy, origin,
            _loggingContext.make("runtime.scheduler.worker_" + std::to_string(w_id._value)),
            _config.worker, tracing, _executionContext));
    }
}

Scheduler::~Scheduler() {
    if (_executionContext.control.state() != SchedulerState::Stopped) shutdown();
}
