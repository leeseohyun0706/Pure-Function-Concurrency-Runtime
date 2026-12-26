
#ifndef CONCAL_WIDE_H
#define CONCAL_WIDE_H

#include "benchmark_configuration.h++"
#include <pure/runtime.h++>

using namespace arcrill;

inline uint64_t busy_work(uint64_t seed, size_t complexity)
{
    uint64_t x = seed;
    for (size_t i = 0; i < complexity; ++i) {
        x ^= x >> 12;
        x ^= x << 25;
        x ^= x >> 27;
        x *= 0x2545F4914F6CDD1DULL;
    }
    return x;
}

struct WideWorkload {
    static constexpr auto name = "Wide";

    WorkloadParameters params;

    template<typename RuntimeT>
    auto setup(RuntimeT& rt) {
        return rt.func_register(busy_work);
    }

    template<typename RuntimeT, typename Fn>
    WorkloadResult run(RuntimeT& runtime, const Fn& fn) {

        auto outputs = util::map_range(0, params.task_count, [&](size_t i) {
           return runtime.invoke(fn, i + 1, params.complexity);
        });

        for (auto& output : outputs) {
            auto value = *output;
            benchmark::DoNotOptimize(value);
        }

        return {params.task_count};
    }
};

#endif //CONCAL_WIDE_H
