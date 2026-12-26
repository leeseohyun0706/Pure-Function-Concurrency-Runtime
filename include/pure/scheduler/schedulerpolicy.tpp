#pragma once

#include "schedulerpolicy.h++"
#include <pure/worker/execution_context.h++>
#include <pure/worker/worker.h++>

#include <pure/core/defines.h++>

namespace arcrill {
    static constexpr size_t MAX_BATCH_SIZE = 64;

    template<Policiable Policy>
    SchedulerPolicy<Policy>::SchedulerPolicy(
        std::vector<WorkerOwnerPtr<Policy>>& _workers,
        SchedulerConfiguration& config,
        WorkerExecutionContext& context,
        _LoggerT logger
        ) noexcept
        : _config(config), _workers(_workers), _logger(logger), _context(context)
    {
    }


    template<Policiable Policy>
    size_t SchedulerPolicy<Policy>::batch_steal_from_worker(
        TaskRawPtr& out,
        Worker<Policy>& thief,
        Worker<Policy>& victim
        ) {

        assert(_config.bulk_stealing_batch_size >= 1);
        assert(_config.bulk_stealing_batch_size <= MAX_BATCH_SIZE);

        std::array<TaskRawPtr, MAX_BATCH_SIZE> buffer{};

        auto output = std::span{buffer}.first(_config.bulk_stealing_batch_size);

        const auto count = victim._deque.steal_bulk(output);
        if (count == 0) return 0;

        for (size_t i = 1; i < count; ++i) {
            thief._deque.push(output[i]);
        }
        if (count > 1) _context.signal.notify_one();
        out = output[0];

        return count; // including a first element
    }


    template<Policiable Policy>
    size_t SchedulerPolicy<Policy>::try_steal_from_workers(TaskRawPtr& out, Worker<Policy>& thief) {
        // TODO : Create other work-stealing logics (Currently, searching all workers)

        const size_t n = _workers.size();
        const size_t start = thief.workerId()._value - 1; // Start with current index

        auto try_steal_from = [&](size_t idx) -> size_t {
            auto& victim = *_workers[idx];
            if constexpr(Policy::stealing_mode == StealingMode::Bulk) {
                return batch_steal_from_worker(out, thief, victim);
            } else {
                return victim.try_steal(out) ? 1 : 0;
            }
        };

        return thief._victimSelection.select(start, n, try_steal_from);
    }

    template<Policiable Policy>
    size_t SchedulerPolicy<Policy>::refill_from_global(TaskRawPtr& out, WorkerTaskQueue& _deque) {
        if constexpr (Policy::refill_mode == RefillMode::Bulk) {
            assert(_config.global_queue_batch_size >= 1);
            assert(_config.global_queue_batch_size <= MAX_BATCH_SIZE);

            std::array<TaskRawPtr, MAX_BATCH_SIZE> buffer{};

            auto output = std::span{buffer}.first(_config.global_queue_batch_size);
            const auto count = _injectionQueue.pop_bulk(output);

            if (count == 0) return 0;
            out = output[0];

            for (size_t i = 1; i < count; ++i) {
                _deque.push(output[i]);
            }
            if (count > 1) _context.signal.notify_one();

            return count;
        }else {
            if (!_injectionQueue.try_pop(out)) return 0;
            return 1;
        }
    }

    template<Policiable Policy>
    bool SchedulerPolicy<Policy>::try_find_task(TaskRawPtr& out, WorkerTaskQueue& _deque) {
        // First, try to pop from local thread deque.
        if (_deque.try_pop(out)) {
            return true;
        }
        // Second, try to pop from global queue.
        if (const size_t count = refill_from_global(out, _deque); count > 0)
            return true;
        return false;
    }

    template<Policiable Policy>
    void SchedulerPolicy<Policy>::inject(TaskRawPtr task) {
        if (!_injectionQueue.try_push(task)) {
            if constexpr (Policy::logging_enable)
                FFF_LOG_ERROR(_logger, "global injection queue is full; task {} was not enqueued (enable 'overflow_enable' on template arguments).", task->taskId());
            std::terminate();
        }
        _context.signal.notify_one();
    }

    template<Policiable Policy>
    void SchedulerPolicy<Policy>::enqueue_ready(TaskRawPtr task) {

        if constexpr (Policy::latency_enable) {
            if (Policy::LatencySamplerT::select(task->taskId())) {
                task->mark_ready(Policy::LatencyClockT::now_ns());
            }
        }

        if (auto* w = current_worker<Policy>(); w &&  w->belongs_to(*this))
            w->submit(task);
        else
            inject(task);

        // if constexpr (Policy::stats_enable)
        //     _context.stats.submitted();
    }

    template<Policiable Policy>
    Logger& SchedulerPolicy<Policy>::spdlog_for_caller() {
        if (auto* w = current_worker<Policy>(); w && w->belongs_to(*this)) return w->logger();
        return _logger;
    }
}