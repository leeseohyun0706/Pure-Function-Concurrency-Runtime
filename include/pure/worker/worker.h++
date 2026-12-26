
#ifndef CONCAL_WORKER_H
#define CONCAL_WORKER_H

#include <spdlog/spdlog.h>
#include <thread>

#include <pure/core/aliases.h++>
#include <pure/core/configuration.h++>
#include <pure/task/task.h++>

#include <pure/worker/worker_stats.h++>
#include <pure/concurrency/chase_lev_deque.h++>

#include "pure/metrics/latency_summary.h++"
#include "tracing/worker_trace.h++"

namespace arcrill {
    // enum class WorkerState {
    //     Running,
    //     Searching, // For pop from local deque or steal from other worker.
    //     Parked,
    //     Stopped
    // };

    struct DisabledHistogram {};
    struct DisabledTracing {
        explicit DisabledTracing(TracingConfiguration&, WorkerId, TraceRecorder::Clock::time_point) noexcept {}
    };


    template<Policiable Policy>
    class Worker {
    private:

        WorkerConfiguration& _config;
        WorkerId _workerId;
        WorkerStats _stats;

        [[no_unique_address]] typename Policy::VictimSelectionT _victimSelection;
        [[no_unique_address]] std::conditional_t<Policy::latency_enable, typename Policy::LatencyHistogramT, DisabledHistogram> _schedulingHistogram;

        WorkerTaskQueue _deque;

        std::thread _thread;
        std::atomic<bool> _stop_requested{false};
        // std::atomic<bool> _is_stopped{true}; // Thread Stop
        // std::atomic<WorkerState> _state{WorkerState::Stopped};
        SchedulerPolicy<Policy>& _policy;

        // Debugging
        [[no_unique_address]] std::conditional_t<Policy::tracing_enable, WorkerTrace, DisabledTracing> _tracer;
        [[no_unique_address]] std::conditional_t<Policy::logging_enable, Logger&, DisabledLogger> _logger;

        WorkerExecutionContext& _context;
        Policy::TaskAllocatorT& _allocator;

        ///> return a task from a whole finding process (if a result is tasks, it returns a first found task).
        TaskOwnerPtr<typename Policy::TaskAllocatorT> find_task();

        ///> block the worker thread until wake signal is received
        void park(uint64_t epoch);

        ///> execute a task and make it complete
        void task_run(TaskRawPtr task);

        ///> thread-execution
        void run();

        friend class SchedulerPolicy<Policy>;
    public:

        WorkerId workerId() const noexcept {
            return _workerId;
        }

        explicit Worker(
            WorkerId workerId,
            SchedulerPolicy<Policy>& policy,
            TraceRecorder::Clock::time_point origin,
            decltype(_logger) logger,
            WorkerConfiguration& config,
            TracingConfiguration& tracingConfig,
            WorkerExecutionContext &context,
            Policy::TaskAllocatorT& allocator
        ) :
        _config(config),
        _workerId(workerId),
        _victimSelection(42 ^ workerId._value),
        _deque(_config.initial_deque_capacity),
        _policy(policy),
        _tracer(tracingConfig, workerId, origin),
        _logger(logger),
        _context(context),
        _allocator(allocator)
        {
        }

        // Warning: Worker::join() does not mean to wait as long as local deque is not empty; it's thread-join.
        void join();
        void wake() noexcept;
        void submit(TaskRawPtr task);

        void start();

        // This is only called by other threads.
        bool try_steal(TaskRawPtr& out) noexcept; // Try to steal from the worker.


        // Because worker thread could be still running when stop signal is received, there are two ways in scheduler policy:
        // First : Just entirely stop the worker when stop is requested, regardless of whether local deque is empty or not (SchedulerConfiguration::ShutdownMode::Cancel).
        // Second : Stop the worker after all tasks in local deque entirely popped (SchedulerConfiguration::ShutdownMode::Drain).
        // These two options are applied by the SchedulerConfiguration::shutdown_mode
        void stop_request() noexcept;

        /**
         * @brief Returns a span of list containing worker's events.
         */
        std::span<const TraceEvent> records() const;

        Logger& logger() const noexcept { return _logger; }
        WorkerStats::Snapshot stats() const noexcept { return _stats.snapshot(); }

        auto& scheduling_latency() const noexcept requires(Policy::latency_enable) {
            return _schedulingHistogram;
        }

        void help_until(const std::atomic<ResultState>& ready);
        bool belongs_to(const auto& policy) const noexcept { return &policy == &_policy; }
    };

    // inline std::string_view format_as(WorkerState ws) {
    //     switch (ws) {
    //         case WorkerState::Running:
    //             return "running";
    //         case WorkerState::Searching:
    //             return "searching";
    //         case WorkerState::Parked:
    //             return "parked";
    //         case WorkerState::Stopped:
    //             return "stopped";
    //         default:
    //             return "unknown";
    //     }
    // }


    template<typename Policy>
    Worker<Policy>* current_worker();
}
#include "worker.tpp"

#endif //CONCAL_WORKER_H
