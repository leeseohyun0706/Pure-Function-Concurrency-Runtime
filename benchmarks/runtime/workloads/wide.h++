
#ifndef CONCAL_WIDE_H
#define CONCAL_WIDE_H

#include "benchmark_configuration.h++"


struct WideWorkload {
    static constexpr auto name = "Wide";

    WorkloadParameters params;

    template<typename RuntimeT>
    auto setup(RuntimeT& rt) { return rt.func_register(busy_work); }

    template<typename RuntimeT, typename Fn>
    WorkloadResult run(RuntimeT& runtime, const Fn& fn) {
        std::vector<OutputRef<uint64_t>> outputs;
        outputs.reserve(params.task_count);

        for (size_t i = 0; i < params.task_count; ++i) {
            outputs.push_back(runtime.invoke(fn, i + 1, params.complexity));
        }

        for (auto& output : outputs) {
            auto value = *output;
            benchmark::DoNotOptimize(value);
        }

        return {params.task_count};
    }
};

#endif //CONCAL_WIDE_H
