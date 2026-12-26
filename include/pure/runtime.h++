

#ifndef CONCAL_RUNTIME_H
#define CONCAL_RUNTIME_H
#include <pure/logging/logger.h++>
#include <pure/core/configuration.h++>
#include <pure/task/task.h++>

#include <pure/core/aliases.h++>
#include <pure/core/stats.h++>
#include <pure/func_registry.h++>

#include <pure/metrics/latency_summary.h++>


namespace arcrill {

    /**
     *
     * @brief a deleter for smart pointer's of task with a custom Allocator.
     */
    template<typename Allocator>
    struct TaskDeleter {
        Allocator* allocator;

        void operator()(Task* task) const noexcept {
            task->destroy(allocator);
        }
    };

    template<Policiable Policy = PolicyConfiguration>
    class Runtime {
    private:
        IdGenerator<FuncId> _funcIdGenerator;
        IdGenerator<TaskId> _taskIdGenerator;

        RuntimeConfiguration _runtimeConfig;
        FuncRegistry _funcRegistry;
        Policy::TaskAllocatorT _taskAllocator;

        [[no_unique_address]] std::conditional_t<Policy::logging_enable, LoggingContext, DisabledLoggingContext> _loggingContext;
        Scheduler<Policy> _scheduler;

        [[no_unique_address]] std::conditional_t<Policy::logging_enable, Logger&, DisabledLogger> _logger;

        void admit() noexcept;

        /// call _scheduler->seal(task)
        void seal(TaskRawPtr& task);

        template<typename R, typename... Params, typename... Args>
        auto create_task(
            TaskId id,
            const PureFunc<R(Params...)>& fn,
            Args&&... args
        ) {
            using TaskType = PureFuncTask<typename Policy::TaskAllocatorT, R(Params...), std::decay_t<Params>...>;

            return std::unique_ptr<TaskType, TaskDeleter<typename Policy::TaskAllocatorT>>(
                _taskAllocator.template create<TaskType>(id, fn, std::forward<Args>(args)...),
                TaskDeleter{&_taskAllocator}
            );
        }

        template<typename R, typename TaskT>
        static OutputRef<R> make_output_ref(const std::unique_ptr<TaskT, TaskDeleter<typename Policy::TaskAllocatorT>>& task) {
            return OutputRef<R>{task->output()};
        }

    public:

        explicit Runtime(const RuntimeConfiguration& config = RuntimeConfiguration::load_from_env());
        ~Runtime();

        void start();

        ///> shutdown() should be called before a Runtime deconstruct.
        void shutdown();

        /**
         * @brief register a function into the function registry and return its handling.
         *
         * @warning func_register() should be called after start() of its runtime.
         */
        template<typename F>
        auto func_register(F&& fn) {
            using T = std::decay_t<F>;
            using Signature = typename deduce_signature<T>::type;

            return _funcRegistry.add<Signature>(_funcIdGenerator.next(), std::forward<F>(fn));
        }

        template<typename R, typename... Args1, typename... Args2>
        auto invoke(const PureFunc<R(Args1...)>& fn, Args2&&... args) {

            auto task = create_task(_taskIdGenerator.next(), fn, args...);
            auto output = make_output_ref<R>(task);

            admit();

            // Add dependency for Child Task indicating reference input.
            task->attach_dependencies(args...);

            // Move ownership to raw.
            TaskRawPtr raw = task.release();

            seal(raw);

            return output;
        }

        void exportTrace(std::ostream& os);

        const RuntimeConfiguration& getRuntimeConfig() const noexcept { return _runtimeConfig; }

        RuntimeStatsSnapshot stats_snapshot() const;
        RuntimeLatencySnapshot latency_snapshot() const requires(Policy::latency_enable);
    };


    namespace util {
        template<typename Func>
        auto map_range(size_t begin, size_t end, Func&& fn) {
            using R = std::remove_cvref_t<std::invoke_result_t<const Func&, std::size_t>>;

            std::vector<R> results;
            results.reserve(end - begin);

            for (auto i = begin; i < end; ++i) {
                results.emplace_back(std::invoke(std::as_const(fn), i));
            }
            return results;
        }

        // Get reduced one output ref
        template<typename T, typename F, typename Policy>
        OutputRef<T> reduce(
            Runtime<Policy>& runtime,
            const F& operation,
            std::vector<OutputRef<T>> inputs
        ) {
            if (inputs.empty())
                throw std::invalid_argument("Empty reduction");


            while (inputs.size() > 1) {
                std::vector<OutputRef<T>> nexts;

                nexts.reserve((inputs.size() + 1) / 2);
                for (size_t i = 0; i < inputs.size(); i += 2) {
                    if (i + 1 < inputs.size()) {
                        nexts.push_back(
                            runtime.invoke(operation, inputs[i], inputs[i + 1])
                        );
                    }else {
                        nexts.push_back(inputs[i]);
                    }
                }

                inputs = std::move(nexts);
            }

            return std::move(inputs.front());
        }
    }
}

#include "runtime.tpp"

#endif //CONCAL_RUNTIME_H
