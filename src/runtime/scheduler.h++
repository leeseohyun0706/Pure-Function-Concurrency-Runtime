
#ifndef CONCAL_SCHEDULER_H
#define CONCAL_SCHEDULER_H

#include "pure/task.h++"
#include "pure/configuration.h++"
#include "schedulerpolicy.h++"
#include "runtime/execution_context.h++"

class LoggingContext;



/*
 * Scheduler distributes tasks through worker threads.
 */
template<typename Policy>
class Scheduler {
private:

    size_t _schedulerId{0};

    WorkerExecutionContext _executionContext;

    IdGenerator<WorkerId> _workerIdGenerator;
    std::vector<WorkerOwnerPtr<Policy>> _workers;


    SchedulerConfiguration& _config;
    LoggingContext &_loggingContext;

    Logger& _logger;

    SchedulerPolicy<Policy> _policy;

    void stop_request() ;
    void join_worker() const;

public:

    explicit Scheduler(LoggingContext& loggingContext, SchedulerConfiguration& config, TracingConfiguration& tracing);
    ~Scheduler();

    void start();
    void shutdown();
    
    auto& getPolicy() noexcept { return _policy; }
    void exportTrace(std::ostream& out);

    void seal(TaskRawPtr task);
    void admit() { _executionContext.control.admit(); }


    RuntimeStatsSnapshot stats_snapshot() const;

};

#include "scheduler.tpp"

#endif //CONCAL_SCHEDULER_H
