#include "schedulerpolicy.h++"
#include "runtime/worker.h++"
#include <pure/logging/logger.h++>
#include "scheduler.h++"

constexpr size_t MAX_BATCH_SIZE = 64;

SchedulerPolicy::SchedulerPolicy(std::vector<std::unique_ptr<Worker>>& workers, spdlog::logger& logger, SchedulerStats& stats,  SchedulerConfiguration& config, WorkerSignal& signal)
    : _config(config),
    _workers(workers),
    _injectionQueue(1024 * 64),
    _spdlogger(logger),
    _stats(stats),
    _signal(signal)
{
}

// Takes batch size amounts of tasks from globalQueue and push them to local deque.
size_t SchedulerPolicy::transfer_batch(WorkerTaskQueue& _deque) {
    if (_config.bulk_transfer) {
        assert(_config.global_queue_batch_size >= 1);
        assert(_config.global_queue_batch_size <= MAX_BATCH_SIZE);

        std::array<Task*, MAX_BATCH_SIZE> buffer;

        auto output = std::span{buffer}.first(_config.global_queue_batch_size);

        const auto count =  _injectionQueue.pop_bulk(output);

        for (size_t i = 0; i < count; ++i) {
            _deque.push(output[i]);
        }

        return count;
    }

    size_t r = 0;
    for (size_t i = 1; i < _config.global_queue_batch_size; i++) {
        auto* task = _injectionQueue.try_pop();
        if (!task) break;
        _deque.push(task);
        ++r;
    }
    return r;
}


size_t SchedulerPolicy::batch_steal_from_worker(TaskRawPtr& out, WorkerTaskQueue& thief, WorkerTaskQueue &victim) {

    assert(_config.work_stealing);
    assert(_config.bulk_stealing);
    assert(_config.bulk_stealing_batch_size >= 1);
    assert(_config.bulk_stealing_batch_size <= MAX_BATCH_SIZE);


    std::array<TaskRawPtr, MAX_BATCH_SIZE> buffer;

    auto output = std::span{buffer}.first(_config.bulk_stealing_batch_size);

    const auto count = victim.steal_bulk(output);
    if (count == 0) return 0;

    if (count > 1) {
        for (size_t i = 1; i < count; ++i) {
                thief.push(output[i]);
        }
    }
    out = output[0];

    return count; // including a first element
}

size_t SchedulerPolicy::try_steal_from_workers(TaskRawPtr& out, Worker& thief) {
    // TODO : Create other work-stealing logics (Currently, searching all workers)

    if (!_config.work_stealing) return 0; // Is there any more awesome way to create configuration branch?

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


        if (_config.bulk_stealing) {
            if (const auto count = batch_steal_from_worker(out, thief.get_deque(), victim.get_deque()); count > 0) return count;
        }
        else {
            out = victim.try_steal();
            if (out) return 1;
        }
    }

    return 0;
}

Task* SchedulerPolicy::refill_from_global(WorkerTaskQueue& _deque) {

    auto* first = _injectionQueue.try_pop();
    // If global queue is empty.
    if (!first) return nullptr;

    if (transfer_batch(_deque) > 0) _signal.notify_one();
    return first;
}


TaskRawPtr SchedulerPolicy::try_find_task(WorkerTaskQueue& _deque) {
    // First, try to pop from local thread deque.
    TaskRawPtr task{nullptr};

    if (_deque.try_pop(task)) {
        return task;
    }
    // Second, try to steal from global queue.
    if (auto* gtask = refill_from_global(_deque))
        return gtask;
    return nullptr;
}


void SchedulerPolicy::inject(Task *task) {
    if (!_injectionQueue.try_push(task)) {
        FFF_LOG_ERROR(_spdlogger, "global injection queue is full; task {} was not enqueued.", task->taskId());
        throw std::runtime_error("global injection queue is full");
    }
    _signal.notify_one();
}

void SchedulerPolicy::enqueue_ready(Task *task) {
    if (auto*w = current_worker(); w &&  w->belongs_to(*this)) {
        w->submit(task);
    }
    else inject(task);

    _stats.submitted();
}

spdlog::logger & SchedulerPolicy::spdlog_for_caller() {
    if (auto* w = current_worker(); w && w->belongs_to(*this)) return w->spdlogger();
    return _spdlogger;
}
