
#ifndef CONCAL_SCHEDULER_H
#define CONCAL_SCHEDULER_H

#include <pure/core/configuration.h++>
#include "schedulerpolicy.h++"
#include <pure/worker/execution_context.h++>

namespace arcrill {
    class LoggingContext;



    /**
     * @brief manages its workers with responsible for Worker construction and storing SchedulerPolicy
     * that manages task scheduling.
     */
    template<Policiable Policy>
    class Scheduler {
    private:
        using _LoggerT = std::conditional_t<Policy::logging_enable, Logger&, DisabledLogger>;
        using _LoggingContextT = std::conditional_t<Policy::logging_enable, LoggingContext&, DisabledLoggingContext>;

        size_t _schedulerId{0};

        WorkerExecutionContext _executionContext;

        IdGenerator<WorkerId> _workerIdGenerator;
        std::vector<WorkerOwnerPtr<Policy>> _workers;


        SchedulerConfiguration& _config;

        [[no_unique_address]] _LoggingContextT _loggingContext;
        [[no_unique_address]] _LoggerT _logger;

        SchedulerPolicy<Policy> _policy;
        Policy::TaskAllocatorT& _allocator;

        void stop_request() noexcept;
        void join_worker() const;

    public:

        explicit Scheduler(
            _LoggingContextT loggingContext,
            SchedulerConfiguration& config,
            TracingConfiguration& tracing,
            Policy::TaskAllocatorT& alloc);

        ~Scheduler();

        void start();
        void shutdown();

        void exportTrace(std::ostream& out);

        void seal(TaskRawPtr& task);
        void admit() noexcept { _executionContext.control.admit(); }

        RuntimeLatencySnapshot latency_snapshot() const requires(Policy::latency_enable);
        RuntimeStatsSnapshot stats_snapshot() const requires(Policy::stats_enable);

    };
}

#include "scheduler.tpp"

#endif //CONCAL_SCHEDULER_H
