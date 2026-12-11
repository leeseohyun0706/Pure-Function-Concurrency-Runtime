#include "schedulerpolicy.h++"
#include "runtime/worker.h++"
#include <pure/logging/logger.h++>
#include "scheduler.h++"

constexpr size_t MAX_BATCH_SIZE = 64;

SchedulerPolicy::SchedulerPolicy(std::vector<WorkerOwnerPtr>& _workers, SchedulerConfiguration& config, WorkerExecutionContext& context, spdlog::logger& logger)
    : _config(config), _workers(_workers), _spdlogger(logger), _context(context)
{
}



size_t SchedulerPolicy::batch_steal_from_worker(TaskRawPtr& out, WorkerTaskQueue& thief, WorkerTaskQueue &victim) {

    assert(_config.work_stealing);
    assert(_config.bulk_stealing);
    assert(_config.bulk_stealing_batch_size >= 1);
    assert(_config.bulk_stealing_batch_size <= MAX_BATCH_SIZE);


    std::array<TaskRawPtr, MAX_BATCH_SIZE> buffer{};

    auto output = std::span{buffer}.first(_config.bulk_stealing_batch_size);

    const auto count = victim.steal_bulk(output);
    if (count == 0) return 0;

    for (size_t i = 1; i < count; ++i) {
        thief.push(output[i]);
    }
    if (count > 1) _context.signal.notify_one();
    out = output[0];

    return count; // including a first element
}


template<StealingMode stealing_mode>
size_t SchedulerPolicy::try_steal_from_workers(TaskRawPtr& out, Worker& thief) {
    // TODO : Create other work-stealing logics (Currently, searching all workers)

    if constexpr (stealing_mode == StealingMode::Disabled)
        return 0;

    const size_t n = _workers.size();
    const size_t start = thief.workerId()._value; // Start with current index

    for (size_t i = 0; i < n; ++i) {
        // let start = 2, n = 4
        // when i = 0, victim = 2,
        // when i = 1, victim = 3,
        // when i = 2, victim = 0,
        // when i = 3, victim = 1.
        auto& victim = *_workers[(start + i) % n];
        if (&victim == &thief) continue;

        if constexpr (stealing_mode == StealingMode::Bulk) {
            if (const auto count = batch_steal_from_worker(out, thief.get_deque(), victim.get_deque()); count > 0) return count;
        } else {
            if (victim.try_steal(out)) return 1;
        }
    }

    return 0;
}

size_t SchedulerPolicy::refill_from_global(TaskRawPtr& out, WorkerTaskQueue& _deque) {

    if (_config.bulk_transfer) {
        assert(_config.global_queue_batch_size >= 1);
        assert(_config.global_queue_batch_size <= MAX_BATCH_SIZE);

        const auto batch_size = _config.global_queue_batch_size;

        std::array<TaskRawPtr, MAX_BATCH_SIZE> buffer{};

        auto output = std::span{buffer}.first(batch_size);
        const auto count = _injectionQueue.pop_bulk(output);

        if (count == 0) return 0;
        out = output[0];

        for (size_t i = 1; i < count; ++i) {
            _deque.push(output[i]);
        }
        if (count > 1) _context.signal.notify_one();

        return count;
    }

    if (!_injectionQueue.try_pop(out)) return 0;

    return 1;
}


bool SchedulerPolicy::try_find_task(TaskRawPtr& out, WorkerTaskQueue& _deque) {
    // First, try to pop from local thread deque.
    if (_deque.try_pop(out)) {
        return true;
    }
    // Second, try to steal from global queue.
    if (const size_t count = refill_from_global(out, _deque); count > 0)
        return true;
    return false;
}


void SchedulerPolicy::inject(Task *task) {
    if (!_injectionQueue.try_push(task)) {
        FFF_LOG_ERROR(_spdlogger, "global injection queue is full; task {} was not enqueued.", task->taskId());
        throw std::runtime_error("global injection queue is full");
    }
    _context.signal.notify_one();
}

void SchedulerPolicy::enqueue_ready(Task *task) {
    if (auto*w = current_worker(); w &&  w->belongs_to(*this)) {
        w->submit(task);
    }
    else inject(task);

    _context.stats.submitted();
}

spdlog::logger& SchedulerPolicy::spdlog_for_caller() {
    if (auto* w = current_worker(); w && w->belongs_to(*this)) return w->spdlogger();
    return _spdlogger;
}

template size_t
SchedulerPolicy::try_steal_from_workers<StealingMode::Single>(
    TaskRawPtr&,
    Worker&
);

template size_t
SchedulerPolicy::try_steal_from_workers<StealingMode::Bulk>(
    TaskRawPtr&,
    Worker&
);