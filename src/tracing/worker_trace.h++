

#ifndef CONCAL_WORKER_TRACE_H
#define CONCAL_WORKER_TRACE_H


#include <pure/concurrency/spsc_queue.h++>
#include <pure/core/configuration.h++>
#include <pure/core/id.h++>
#include "tracing/trace_recorder.h++"
#include "tracing/trace_scope.h++"

namespace arcrill {
    class WorkerTrace {
    private:
        WorkerRecordBuffer _buffer;
        TraceRecorder _recorder;

    public:
        // explicit WorkerTrace(TraceRecorder& recorder) : _recorder(recorder) {}
        explicit WorkerTrace(TracingConfiguration& config, WorkerId workerId, TraceRecorder::Clock::time_point origin)
        : _buffer(config.buffer_size),
        _recorder(_buffer, workerId, origin, config)
        {
        }


        void task_started(TaskId id) noexcept {
            _recorder.instant(TraceEventKind::TaskStarted, id);
        }

        void task_finished(TaskId id) noexcept {
            _recorder.instant(TraceEventKind::TaskFinished, id);
        }

        void steal_attempted() noexcept {
            _recorder.instant(TraceEventKind::StealAttempted);
        }

        void steal_successes(TaskId id) noexcept {
            _recorder.instant(TraceEventKind::StealSucceed, id);
        }

        void steal_failed() noexcept {
            _recorder.instant(TraceEventKind::StealFailed);
        }

        TraceScope task_execution(TaskId id) noexcept {
            return TraceScope{
                _recorder,
                TraceEventKind::TaskExecution,
                id};
        }

        TraceScope parking(uint64_t epoch) noexcept {
            return TraceScope{
                _recorder,
                TraceEventKind::WorkerParking,
                {0}, epoch};
        }

        [[nodiscard]] auto events() const noexcept { return _buffer.events(); }
        [[nodiscard]] size_t count() const noexcept { return _buffer.count(); }
        [[nodiscard]] size_t dropped() const noexcept { return _buffer.dropped(); }
    };
}

#endif //CONCAL_WORKER_TRACE_H
