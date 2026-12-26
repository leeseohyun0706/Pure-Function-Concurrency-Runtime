

#ifndef CONCAL_TRACE_SCOPE_H
#define CONCAL_TRACE_SCOPE_H
#include "tracing/trace_recorder.h++"

namespace arcrill {
    class TraceScope {
    private:
        TraceRecorder& _recorder;
        TraceEventKind _kind;
        TaskId _taskId;
        uint64_t _value;
        uint64_t _startNs;

    public:
        TraceScope(TraceRecorder& recorder, TraceEventKind kind, TaskId taskId = {0}, uint64_t value = 0) noexcept
        : _recorder(recorder),
        _kind(kind),
        _taskId(taskId),
        _value(value),
        _startNs(recorder.enabled() ? _recorder.nowNs() : 0)
        {}

        TraceScope(const TraceScope&) = delete;
        TraceScope(TraceScope&&) = delete;
        TraceScope& operator=(const TraceScope&) = delete;
        TraceScope& operator=(TraceScope&&) = delete;

        ~TraceScope() noexcept {
            if (!_recorder.enabled()) return;
            _recorder.span(_kind, _taskId, _startNs, _recorder.nowNs(), _value);
        }
    };
}

#endif //CONCAL_TRACE_SCOPE_H
