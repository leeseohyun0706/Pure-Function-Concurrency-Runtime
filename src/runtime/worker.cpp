#include "worker.h++"
#include "schedulerpolicy.h++"
#include <pure/logging/logger.h++>
#include <spdlog/stopwatch.h>

#include "scheduler.h++"

thread_local Worker* tls_worker = nullptr;

// Return local worker indicating called thread
Worker* current_worker() {
    return tls_worker;
}


// Return string explanation of given exception pointer
std::string describe(const std::exception_ptr& error) {
    try { std::rethrow_exception(error); }
    catch (const std::exception& e) { return e.what(); }
    catch (...) { return "unknown exception"; }
}

// Run given task and handle error from that task.
void Worker::task_run(Task *task) {
    _state.store(WorkerState::Running, std::memory_order_release);
    ExecResult result;

    _tracer.task_started(task->taskId());
    {
        auto scope = _tracer.task_execution(task->taskId());
        result = task->execute();
    }

    switch (result.status) {
        case ExecResult::Status::Ok:
            _context.stats.completed();
            break;
        case ExecResult::Status::Failed :
            FFF_LOG_ERROR(_logger, "task {} threw : {}", task->taskId(), describe(result.error));
            _context.stats.failed();
            break;
        case ExecResult::Status::Skipped :
            FFF_LOG_DEBUG(_logger, "task {} skipped: parents failed", task->taskId());
            _context.stats.skipped();
            break;
    }
    task->complete(_policy);
    _context.control.retire();
    _tracer.task_finished(task->taskId());
    _stats.task_executed();
}

template<StealingMode stealing_mode>
TaskOwnerPtr Worker::find_task() {

    TaskRawPtr raw;

    // Try pop from local queue and global queue
    if (_policy.try_find_task(raw, _deque)) {
        return TaskOwnerPtr{raw};
    }

    if constexpr (stealing_mode != StealingMode::Disabled) {
        _stats.steal_attempted();
        _tracer.steal_attempted();

        // Try to steal from another deque by SchedulerPolicy
        if (auto steal_count = _policy.try_steal_from_workers<stealing_mode>(raw, *this); steal_count > 0) {
            _stats.steal_succeeded();
            _stats.stolen_task(steal_count);
            _tracer.steal_successed(raw->taskId());
            return TaskOwnerPtr{raw};
        }
        _tracer.steal_failed();
    }

    return nullptr;
}

void Worker::park(uint64_t epoch) {

    _stats.park_attempted();
    _state.store(WorkerState::Parked, std::memory_order_release);

    {
        auto scope = _tracer.parking(epoch);
        // wait(observed) makes a current thread block as long as _wakeEpoch is the same as observed.
        // What if this part be spin-lock?
        _context.signal.wait(epoch);
    }

}

/*
 * Current Worker State Changes
 *
 * Worker::Run() -> Set Searching -> Try Find Task -> Try Steal -> Set Parked
 *
 */
template<WorkerConfiguration::IdleStrategy idle_strategy, StealingMode stealing_mode>
void Worker::run() {
        tls_worker = this;

        FFF_LOG_DEBUG(_logger, "thread started");
        spdlog::stopwatch sw;
        // As long as atomic variable _is_stopped is false (Use acquire to read released value).
        while (true) {
            // Store wakeEpoch because it could change (new wakeup) during trying pop and steal.
            const auto observed = _context.signal.snapshot();

            _state.store(WorkerState::Searching, std::memory_order_release);

            if (auto task = find_task<stealing_mode>()) {
                task_run(task.get());
                continue;
            }

            if (_is_stopped.load(std::memory_order_acquire))
                break;

            if constexpr (idle_strategy == WorkerConfiguration::IdleStrategy::Park) {
                park(observed);
            }
            else if constexpr (idle_strategy == WorkerConfiguration::IdleStrategy::Yield) {
                std::this_thread::yield();
            }
            else if constexpr (idle_strategy == WorkerConfiguration::IdleStrategy::SpinThenPark) {
                park(observed);
            }

        }

        auto exec_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(sw.elapsed());
        _stats.total_execution_ns(exec_ns.count());
        FFF_LOG_DEBUG(_logger,
            "thread exiting, executed={} exec_time={}ms",
            _stats.snapshot().taskExecuted, sw.elapsed_ms().count());
        tls_worker = nullptr;
}

void Worker::join() {
    if (_thread.joinable()) {
        _thread.join();
    }
}

void Worker::wake() {
    _context.signal.notify_one();
    // _recorder.instant(TraceEventKind::WakeSignal, {0}, 0);
}

void Worker::submit(Task *task) {
    if (!task) return;
    // _recorder.instant(TraceEventKind::TaskSubmitted, task->taskId(), 0);
    _deque.push(task);
    wake();
}

void Worker::start(StealingMode stealing_mode) {

    auto dispatch_steal = [&](auto next) {
      switch (stealing_mode) {
          case StealingMode::Bulk :
              next(std::integral_constant<StealingMode, StealingMode::Bulk>{});
              break;
          case StealingMode::Single :
              next(std::integral_constant<StealingMode, StealingMode::Single>{});
              break;
          case StealingMode::Disabled :
              next(std::integral_constant<StealingMode, StealingMode::Disabled>{});
              break;
      }
    };

    // Store false in variable _is_stopped with release.
    _is_stopped.store(false, std::memory_order_release);
    // When start() executes, creates new thread executing Worker::run.
    switch (_config.idle) {
        case WorkerConfiguration::IdleStrategy::Park:
            dispatch_steal([&]<typename Mode>(Mode steal_c) {
                _thread = std::thread(&Worker::run<WorkerConfiguration::IdleStrategy::Park, Mode::value>, this);
            });
            break;
        case WorkerConfiguration::IdleStrategy::Yield:
            dispatch_steal([&]<typename Mode>(Mode steal_c) {
                _thread = std::thread(&Worker::run<WorkerConfiguration::IdleStrategy::Yield, Mode::value>, this);
            });
            break;
        case WorkerConfiguration::IdleStrategy::SpinThenPark :
            dispatch_steal([&]<typename Mode>(Mode steal_c) {
                _thread = std::thread(&Worker::run<WorkerConfiguration::IdleStrategy::SpinThenPark, Mode::value>, this);
            });
            break;
    }

}

void Worker::stop_request() {
    _state.store(WorkerState::Stopped, std::memory_order_release);
    _is_stopped.store(true, std::memory_order_release);
    wake();
}

bool Worker::try_steal(TaskRawPtr& out) {
    return _deque.steal(out);
}

std::span<const TraceEvent> Worker::records() const {
    // Because WorkerRecordBuffer uses std::vector, it doesn't ensure lock-free or mutex something. (Edited)
    if (!_is_stopped.load(std::memory_order_acquire)) {
        throw std::runtime_error("Worker::records() called on running state");
    }

    const auto count = _tracer.count();
    const auto dropped = _tracer.dropped();

    if (dropped > 0)
        FFF_LOG_WARN(_logger, "trace events missed: dropped={}, capacity={}", dropped, count);

    return _tracer.events();
}

