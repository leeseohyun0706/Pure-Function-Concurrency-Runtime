//
// Created by 이서현 on 11/2/26.
//

#ifndef CONCAL_TASK_H
#define CONCAL_TASK_H
#include <functional>
#include "pure/input.h++"
#include "func.h++"
#include "id.h++"
#include <pure/detail/successor_list.h++>
#include <utility>

using SlotType = size_t;

/**
 * @brief Represents the execution state of a task.
 *
 * @note The readiness of task for scheduling is determined separately
 *       by the pending dependency counter.
 */
enum class TaskState {
    Running, ///< Task execution is in progress.
    Completed, ///< Task execution completed successfully.
    Ready, ///< Task has not been reached by a scheduler.
    // Queued,
    // Building,
    // Waiting,
    Failed, ///< Task execution either failed or skipped.
};


/**
 * @brief Describes the outcome of a task execution.
 *
 * @details
 * It's used by workers to handle execution outcomes,
 * update runtime statistics, and report errors.
 *
 * @note The computed value from a task is stored separately in an OutputSlot.
 *
 * @see Task::execute()
 * @see OutputSlot
 */
struct ExecResult {
    /// Classification of a task execution outcome.
    enum class Status {
        Ok, ///< Execution completed successfully.
        Failed, ///< An error occurred during execution.
        Skipped ///< Execution skipped due to an input error.
    } status{Status::Ok};

    /// Stored exception, if any.
    std::exception_ptr error;
};

/*
 * I want this Task class not to use vtable, yet it's really hard idioms in C++ that I need to implement.
 * Otherwise, I can use a fixed type function so that every task has the same argument types and return type.
 */
/**
 * @brief Abstract execution node in the task dependency graph (DAG).
 *
 * Concrete task (final) implementations are responsible for invoking their functions
 * and publishing execution outcomes.
 *
 * @invariant A task MUST not be scheduled before sealing.
 * @invariant A task MUST not execute with unresolved dependencies (determined by _pending).
 *
 * @see PureFuncTask
 * @see SchedulerPolicy
 * @see SuccessorList
 *
 */
class Task  {
protected:
    /// Immutable identifier assigned to the task.
    const TaskId _taskId;

    // Starts at 1 because of seal() guard.
    // Thus, the task cannot become ready while dependencies are still being attached.
    // Also, the task only runs correctly when pending is 0 (otherwise, it would occur output is not ready error).
    std::atomic<uint32_t> _pending{1};
    std::atomic<TaskState> _state{TaskState::Ready};


    std::shared_ptr<Task> _keepAlive; // The ownership of task is owned by itself and managed by pin() and unpin().

    // SuccessorList _successors;
public:

    explicit Task(const TaskId taskId) : _taskId(taskId) {}

    virtual SuccessorList& successors() = 0;
    virtual ~Task() = default;
    virtual ExecResult execute() = 0; // Execute the task function and return its value or error.

    // By using pin() and unpin(), this task owns itself so that it maintains its ownership until call unpin().
    void pin(std::shared_ptr<Task> self) {
        // Instead of using shared_from_this(), directly receive self object from Runtime.
        // It moves the ownership of self into the member '_keepAlive'.
        _keepAlive = std::move(self);
    }
    std::shared_ptr<Task> unpin() { return std::move(_keepAlive); }


    void complete(class SchedulerPolicy& scheduler);
    // void depends_on(Task& parent, EdgeNode& node);

    void depends_on(SuccessorList& successors, EdgeNode& node);
    TaskId taskId() const { return _taskId; }

    bool seal(SchedulerPolicy& scheduler);

    void resolve_dependency(SchedulerPolicy& scheduler);

};

/// Expected input types are convertible with target types or the same types indicating OutputRef.
template<typename A, typename P>
concept InputFor = std::convertible_to<A, P> || std::same_as<std::remove_cvref_t<A>, OutputRef<P>>;



template<typename F, typename ...Args>
class PureFuncTask final : public Task {
protected: // I would ask for c++ WHAT ACTUAL WORTH TO DISTINGUISH BETWEEN PROTECTED AND PRIVATE??? (IT ALWAYS MAKES ME CONFUSE)

    using R = std::invoke_result_t<F, Args...>; // Deduct a return type from FunctionType


    std::array<EdgeNode, sizeof...(Args)> _edges{}; // Each edge maps by each argument of the function

    PureFunc<F> _function;

    // use std::decay_t for generalization.
    std::optional<std::tuple<Input<std::decay_t<Args>>...>> _inputs;

    // Allocate output slot independently
    std::shared_ptr<OutputSlot<R>> _outputs;
    // OutputSlot<R> _outputs;


    ExecResult finish_error(ExecResult::Status status, const std::exception_ptr &error) {
        ExecResult result{status, error};
        _outputs->fail(result.error);
        _state.store(TaskState::Failed, std::memory_order_release);
        _inputs.reset();
        return result;
    }

    std::exception_ptr input_error() {
        std::exception_ptr result{nullptr};
        // Use std::apply to grap errors from inputs
        if (_inputs.has_value())
            std::apply([&](const auto&... in) {
                ((result = result ? result : in.error()), ...);
            }, _inputs.value());

        return result;
    }

    template<typename T>
    static void attach_dependency(
        const T&, size_t&
    ) {}

    template<typename T>
    void attach_dependency(const OutputRef<T>& ref, size_t& index) {
        // depends_on(ref.get_task(), _edges[index++]);
        depends_on(ref.slot()->successors(), _edges[index++]);
    }
public:

    template<typename ... Inputs>
    void attach_dependencies(const Inputs&... inputs) {
        static_assert(sizeof...(Inputs) == sizeof...(Args));

        size_t index = 0;
        (attach_dependency(inputs, index), ...);
    }

    auto& output() const noexcept { return _outputs;}


    // A count of template arguments and a count of inputs should be the same.
    template<typename ...CallArgs>
        requires (sizeof...(CallArgs) == sizeof...(Args)) && (InputFor<CallArgs, Args> && ...)
    explicit PureFuncTask(
        const TaskId& taskId,
        PureFunc<F> function,
        CallArgs&&... inputs
        )
    : Task(taskId),
    _function(std::move(function)),
    _inputs(std::in_place, Input<Args>(std::forward<CallArgs>(inputs))...),
    _outputs(std::make_shared<OutputSlot<R>>())
    {}

    ExecResult execute() override {
        ExecResult result;

        auto &inputs = _inputs.value();
        auto state = _state.load(std::memory_order_acquire);

        // Task only runs when its state is Ready.
        if (state != TaskState::Ready) throw std::logic_error("Task state not ready");

        if (const auto error = input_error()) {
            // If arguments have any errors, the task will be skipped.
            return finish_error(ExecResult::Status::Skipped, error);
        }
        try {
            R output = std::apply(
                [this](const auto&... input) {
                    return _function.invoke(input.resolve()...);
                },
                _inputs.value()
            );

            _outputs->publish(std::move(output));
            _state.store(TaskState::Completed, std::memory_order_release);
            _inputs.reset(); // If it's not, inputs are holding their output refs until program end without freed.
            return result;
        }
        catch (...) {
            // If an exception is detected in a task, it will be failed.
            return finish_error(ExecResult::Status::Failed, std::current_exception());
        }
    }

    TaskState state() const {
        return _state.load(std::memory_order_acquire);
    }

    SuccessorList& successors() override { return _outputs->successors(); }
};


#endif //CONCAL_TASK_H
