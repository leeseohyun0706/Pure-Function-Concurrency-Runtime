

#ifndef CONCAL_RUNTIME_H
#define CONCAL_RUNTIME_H
#include <pure/logging/logger.h++>
#include <pure/configuration.h++>
#include <pure/task.h++>

#include "aliases.h++"
#include "stats.h++"
#include "func_registry.h++"

class Scheduler;

class Runtime {
private:

    RuntimeConfiguration _runtimeConfig;

    LoggingContext _loggingContext;
    std::unique_ptr<Scheduler> _scheduler;
    IdGenerator<FuncId> _funcIdGenerator;
    IdGenerator<TaskId> _taskIdGenerator;

    FuncRegistry _funcRegistry;

    spdlog::logger& _logger;

    void admit();
    void seal(Task& task);

    template<typename R, typename... Params, typename... Args>
    auto create_task(
        const PureFunc<R(Params...)>& fn,
        Args&&... args
    ) {
        // By using std::decay_t, it removes 'const' or '&' stuffs in the type and put a pointer type.
        using TaskType = PureFuncTask<R(Params...), std::decay_t<Params>...>;
        return std::make_unique<TaskType>(_taskIdGenerator.next(), fn, args...);
    }

    template<typename R, typename TaskT>
    static OutputRef<R> make_output_ref(const std::unique_ptr<TaskT>& task) {
        return OutputRef<R>{task->output()};
    }
public:

    explicit Runtime(const RuntimeConfiguration& config = RuntimeConfiguration::load_from_env());

    void start();
    void shutdown();

    template<typename F>
    auto func_register(F&& fn) {
        using T = std::decay_t<F>;
        using Signature = typename deduce_signature<T>::type;

        return _funcRegistry.add<Signature>(_funcIdGenerator.next(), std::forward<F>(fn));
    }

    // template<typename R, typename... Args>
    // auto func_register(R (fn)(Args...)) {
    //     return _funcRegistry.add<R(Args...)>(_funcIdGenerator.next(), fn);
    // }

    // template<typename Signature, typename F>
    // auto func_register(F&& fn) {
    //     return _funcRegistry.add<Signature>(
    //         _funcIdGenerator.next(),
    //         std::forward<F>(fn)
    //     );
    // }


    template<typename R, typename... Args1, typename... Args2>
    auto invoke(const PureFunc<R(Args1...)>& fn, Args2&&... args) {

        auto task = create_task(fn, args...);
        auto output = make_output_ref<R>(task);

        admit();

        // Add dependency for Child Task indicating reference input.
        task->attach_dependencies(args...);

        TaskRawPtr raw = task.release();

        seal(*raw);
        return output;
    }

    ~Runtime();

    void exportTrace(std::ostream& os);

    const RuntimeConfiguration& getRuntimeConfig() const { return _runtimeConfig; }

    RuntimeStatsSnapshot stats_snapshot() const;
};


namespace util {
    template<typename Func>
    auto map_range(size_t begin, size_t end, Func fn) {
        using R = std::remove_cvref_t<std::invoke_result_t<const Func&, std::size_t>>;

        std::vector<R> results;
        results.reserve(end - begin);

        for (auto i = begin; i < end; ++i) {
            results.emplace_back(std::invoke(std::as_const(fn), i));
        }
        return results;
    }
}


#endif //CONCAL_RUNTIME_H
