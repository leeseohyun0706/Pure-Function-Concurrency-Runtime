#pragma once
#include <pure/task/task.h++>
#include <pure/core/defines.h++>
#include <pure/logging/logger.h++>

namespace arcrill {
    // Set task as complete
    void Task::complete(auto& scheduler) noexcept {
        successors().close_and_visit(
          [&scheduler] (Task& child) noexcept {
                child.resolve_dependency(scheduler);
          }
        );
    }

    // Parent is a targeted input dependency that needs to connect with node.
    // Thus, depends_on() connects parent's successor with node
    inline void Task::depends_on(SuccessorList &successors, EdgeNode &node) noexcept {
        node.child = this;

        _pending.fetch_add(1, std::memory_order_relaxed);

        // Put node indicating child into the parent's successor.
        if (!successors.try_attach(node)) {
            _pending.fetch_sub(1, std::memory_order_acq_rel);
        }
    }

    template<typename Policy>
    bool Task::seal(SchedulerPolicy<Policy>& scheduler) {
        resolve_dependency(scheduler);
        return true;
    }

    template<typename Policy>
    void Task::resolve_dependency(SchedulerPolicy<Policy>& scheduler) {
        const auto previous = _pending.fetch_sub(1, std::memory_order_acq_rel);

        if (previous == 0) {
            if constexpr (Policy::logging_enable)
                FFF_LOG_CRITICAL(scheduler.logger(), "task-dependency underflow: taskId={}", _taskId);
            std::terminate();
        }
        // If there is no dependency at the time (also, the early-completed task), make ready itself to the scheduler.
        // pending > 0 means its dependency is not yet resolved, so the pending count of condition that enqueues the task should be 0.
        if (previous == 1) {
            scheduler.enqueue_ready(this);
        }
    }
}