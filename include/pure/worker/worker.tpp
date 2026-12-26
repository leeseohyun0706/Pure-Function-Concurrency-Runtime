#pragma once

#include <pure/core/defines.h++>
#include <pure/logging/logger.h++>

#include "worker.h++"
#include <spdlog/stopwatch.h>

namespace arcrill {
    inline thread_local void* tls_worker = nullptr;

    template<Policiable Policy>
    void Worker<Policy>::help_until(const std::atomic<ResultState>& ready) {
        while (ready.load(std::memory_order_acquire) == ResultState::Empty) {
            if (auto task = find_task()) {
                task_run(task.get());
            } else {
                std::this_thread::yield();
            }
        }
    }

    // Return local worker indicating called thread
    template<typename Policy>
    Worker<Policy>* current_worker() {
        return static_cast<Worker<Policy>*>(tls_worker);
    }


    // Return string explanation of given exception pointer
    inline std::string describe(const std::exception_ptr& error) {
        try { std::rethrow_exception(error); }
        catch (const std::exception& e) { return e.what(); }
        catch (...) { return "unknown exception"; }
    }

    // Run given task and handle error from that task.
    template<Policiable Policy>
    void Worker<Policy>::task_run(TaskRawPtr task) {

        if constexpr (Policy::latency_enable) {
            const auto ready = task->ready_ns();

            if (ready != 0) {
                const auto started = Policy::LatencyClockT::now_ns();
                _schedulingHistogram.record(started - ready);
            }
        }

        // _state.store(WorkerState::Running, std::memory_order_release);
        ExecResult result;

        if constexpr (Policy::tracing_enable)
            _tracer.task_started(task->taskId());
        if constexpr (Policy::tracing_enable) {
            auto scope = _tracer.task_execution(task->taskId());
            result = task->execute();
        } else {
            result = task->execute();
        }

        if constexpr(Policy::stats_enable || Policy::logging_enable) {
            switch (result.status) {
                case ExecResult::Status::Ok:
                    if constexpr (Policy::stats_enable)
                        // _context.stats.completed();
                            _stats.completed();
                    break;
                case ExecResult::Status::Failed :
                    if constexpr (Policy::logging_enable)
                        FFF_LOG_ERROR(_logger, "task {} threw : {}", task->taskId(), describe(result.error));
                    if constexpr (Policy::stats_enable)
                        // _context.stats.failed();
                            _stats.failed();
                    break;
                case ExecResult::Status::Skipped :
                    if constexpr (Policy::logging_enable)
                        FFF_LOG_DEBUG(_logger, "task {} skipped: parents failed", task->taskId());
                    if constexpr (Policy::stats_enable)
                        // _context.stats.skipped();
                            _stats.skipped();
                    break;
            }
        }

        task->complete(_policy);
        _context.control.retire();

        if constexpr (Policy::tracing_enable)
            _tracer.task_finished(task->taskId());
        if constexpr(Policy::stats_enable)
            _stats.task_executed();
    }

    template<Policiable Policy>
    TaskOwnerPtr<typename Policy::TaskAllocatorT> Worker<Policy>::find_task() {

        TaskRawPtr raw;

        // Try pop from local queue and global queue
        if (_policy.try_find_task(raw, _deque)) {
            return TaskOwnerPtr<typename Policy::TaskAllocatorT>{raw, TaskDeleter{&_allocator}};
        }

        if constexpr (Policy::stealing_mode != StealingMode::Disabled) {

            if constexpr(Policy::stats_enable)
                _stats.steal_attempted();
            if constexpr (Policy::tracing_enable)
                _tracer.steal_attempted();

            // Try to steal from another deque by SchedulerPolicy
            if (auto steal_count = _policy.try_steal_from_workers(raw, *this); steal_count > 0) {
                if constexpr (Policy::stats_enable) {
                    _stats.steal_succeeded();
                    _stats.stolen_task(steal_count);
                }

                if constexpr (Policy::tracing_enable)
                    _tracer.steal_successes(raw->taskId());

                return TaskOwnerPtr<typename Policy::TaskAllocatorT>{raw, TaskDeleter{&_allocator}};
            }

            if constexpr (Policy::tracing_enable)
                _tracer.steal_failed();
        }

        return nullptr;
    }

    template<Policiable Policy>
    void Worker<Policy>::park(uint64_t epoch) {

        if constexpr(Policy::stats_enable)
            _stats.park_attempted();

        // _state.store(WorkerState::Parked, std::memory_order_release);

        if constexpr(Policy::tracing_enable) {
            auto scope = _tracer.parking(epoch);
            // wait() makes a current thread block as long as no worker's epoch changes.
            _context.signal.wait(epoch);
        }else {
            _context.signal.wait(epoch);
        }
    }

    /*
     * Current Worker State Changes
     *
     * Worker::Run() -> Set Searching -> Try Find Task -> Try Steal -> Set Parked
     *
     */
    template<Policiable Policy>
    void Worker<Policy>::run() {

        tls_worker = this;

        WaitContext waitContext{this,
                [](void* self, const std::atomic<ResultState>& ready) {
                    static_cast<Worker<Policy>*>(self)->help_until(ready);
        }
        };

        tls_wait_context = &waitContext;

        if constexpr (Policy::logging_enable)
            FFF_LOG_DEBUG(_logger, "thread started");

        uint32_t spin_count = 0;

        spdlog::stopwatch sw;

        // As long as atomic variable _is_stopped is false (Use acquire to read released value).
        while (true) {

            // Store wakeEpoch because it could change (new wakeup) during trying pop and steal.
            const auto observed = _context.signal.snapshot();

            // _state.store(WorkerState::Searching, std::memory_order_release);

            if (auto task = find_task()) {
                task_run(task.get());
                spin_count = 0;
                continue;
            }

            if (_stop_requested.load(std::memory_order_acquire))
                break;

            if constexpr (Policy::idle_strategy == IdleStrategy::Park) {
                park(observed);
            }
            else if constexpr (Policy::idle_strategy == IdleStrategy::Yield) {
                std::this_thread::yield();
            }
            else if constexpr (Policy::idle_strategy == IdleStrategy::SpinThenPark) {
                if (spin_count < _config.spin_before_park) {
                    spin_count++;
                    continue;
                }
                park(observed);
                spin_count = 0;
            }

        }

        const auto exec_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(sw.elapsed());

        if constexpr (Policy::stats_enable)
            _stats.total_execution_ns(exec_ns.count());

        if constexpr (Policy::logging_enable)
            FFF_LOG_DEBUG(_logger,
                "thread exiting, executed={} exec_time={}ms",
                _stats.snapshot().taskExecuted, sw.elapsed_ms().count());

        tls_worker = nullptr;
        tls_wait_context = nullptr;
    }

    template<Policiable Policy>
    void Worker<Policy>::join() {
        if (_thread.joinable()) {
            _thread.join();
        }
    }

    template<Policiable Policy>
    void Worker<Policy>::wake() noexcept {
        _context.signal.notify_one();
    }

    template<Policiable Policy>
    void Worker<Policy>::submit(TaskRawPtr task) {
        if (!task) return;
        _deque.push(task);
        wake();
    }

    template<Policiable Policy>
    void Worker<Policy>::start() {
        _stop_requested.store(false, std::memory_order_release);
        _thread = std::thread(&Worker<Policy>::run, this);
    }

    template<Policiable Policy>
    void Worker<Policy>::stop_request() noexcept {
        // _state.store(WorkerState::Stopped, std::memory_order_release);
        _stop_requested.store(true, std::memory_order_release);
        wake();
    }

    template<Policiable Policy>
    bool Worker<Policy>::try_steal(TaskRawPtr& out) noexcept {
        return _deque.steal(out);
    }

    template<Policiable Policy>
    std::span<const TraceEvent> Worker<Policy>::records() const {
        if constexpr (Policy::tracing_enable) {
            // Because WorkerRecordBuffer uses std::vector, it doesn't ensure lock-free or mutex something. (Edited)
            if (!_stop_requested.load(std::memory_order_acquire)) {
                throw std::runtime_error("Worker::records() called on running state");
            }

            const auto count = _tracer.count();
            const auto dropped = _tracer.dropped();
            if constexpr (Policy::logging_enable)
                if (dropped > 0)
                    FFF_LOG_WARN(_logger, "trace events missed: dropped={}, capacity={}", dropped, count);

            return _tracer.events();
        } else {
            return {};
        }
    }
}
