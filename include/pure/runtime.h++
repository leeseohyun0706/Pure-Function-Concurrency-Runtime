

#ifndef CONCAL_RUNTIME_H
#define CONCAL_RUNTIME_H
#include <pure/logging/logger.h++>
#include <pure/configuration.h++>
#include <pure/task.h++>

#include <pure/aliases.h++>
#include <pure/stats.h++>
#include <pure/func_registry.h++>

template<Policiable Policy = PolicyConfiguration>
class Runtime {
private:

    RuntimeConfiguration _runtimeConfig;

    [[no_unique_address]] std::conditional_t<Policy::logging_enable, LoggingContext, DisabledLoggingContext> _loggingContext;
    Scheduler<Policy> _scheduler;
    IdGenerator<FuncId> _funcIdGenerator;
    IdGenerator<TaskId> _taskIdGenerator;

    FuncRegistry _funcRegistry;

    [[no_unique_address]] std::conditional_t<Policy::logging_enable, Logger&, DisabledLogger> _logger;

    void admit() noexcept;
    void seal(TaskRawPtr& task);

    template<typename R, typename... Params, typename... Args>
    static auto create_task(
        TaskId id,
        const PureFunc<R(Params...)>& fn,
        Args&&... args
    ) {
        // By using std::decay_t, it removes 'const' or '&' stuffs in the type and put a pointer type.
        using TaskType = PureFuncTask<R(Params...), std::decay_t<Params>...>;
        return std::make_unique<TaskType>(id, fn, args...);
    }

    template<typename R, typename TaskT>
    static OutputRef<R> make_output_ref(const std::unique_ptr<TaskT>& task) {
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

}

#include "runtime/runtime.tpp"

#endif //CONCAL_RUNTIME_H
