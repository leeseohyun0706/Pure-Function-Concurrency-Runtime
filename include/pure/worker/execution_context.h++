
#ifndef CONCAL_EXECUTION_CONTEXT_H
#define CONCAL_EXECUTION_CONTEXT_H
#include "worker_signal.h++"
#include <pure/scheduler/scheduler_stats.h++>
#include <pure/scheduler/scheduler_control.h++>


/**
 * @brief a wrapper of contexts that require to control the worker execution.
 */
struct WorkerExecutionContext {
    SchedulerStats stats;
    SchedulerControl control;
    WorkerSignal signal;
};
#endif //CONCAL_EXECUTION_CONTEXT_H
