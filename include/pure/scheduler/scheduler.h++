
#ifndef CONCAL_SCHEDULER_H
#define CONCAL_SCHEDULER_H

#include <pure/configuration.h++>
#include "schedulerpolicy.h++"
#include <pure/worker/execution_context.h++>

class LoggingContext;



/*
 * Scheduler distributes tasks through worker threads.
 */
template<Policiable Policy>
class Scheduler {
private:

    size_t _schedulerId{0};

    WorkerExecutionContext _executionContext;

    IdGenerator<WorkerId> _workerIdGenerator;
    std::vector<WorkerOwnerPtr<Policy>> _workers;


    SchedulerConfiguration& _config;

    [[no_unique_address]] std::conditional_t<Policy::logging_enable, LoggingContext&, DisabledLoggingContext> _loggingContext;
    [[no_unique_address]] std::conditional_t<Policy::logging_enable, Logger&, DisabledLogger> _logger;

    SchedulerPolicy<Policy> _policy;
    Policy::TaskAllocatorT& _allocator;

    void stop_request() noexcept;
    void join_worker() const;

public:

    explicit Scheduler(decltype(_loggingContext) loggingContext, SchedulerConfiguration& config, TracingConfiguration& tracing, Policy::TaskAllocatorT& alloc);
    ~Scheduler();

    void start();
    void shutdown();

    void exportTrace(std::ostream& out);

    void seal(TaskRawPtr& task);
    void admit() noexcept { _executionContext.control.admit(); }

    RuntimeLatencySnapshot latency_snapshot() const requires(Policy::latency_enable);

    RuntimeStatsSnapshot stats_snapshot() const;

};

#include "scheduler.tpp"

#endif //CONCAL_SCHEDULER_H
