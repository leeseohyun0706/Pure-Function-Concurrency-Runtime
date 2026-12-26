#include <benchmark/benchmark.h>
#include <cstdint>

#include "pure/concurrency/chase_lev_deque.h++"

using Deque = arcrill::ChaseLevDeque<uint64_t*>;

static void BM_Deque_push_pop(benchmark::State& state) {
    Deque deque(1024);

    uint64_t dummy = 42;

    for (auto _ : state) {
        deque.push(&dummy);

        uint64_t* tmp;
        deque.try_pop(tmp);

        benchmark::DoNotOptimize(tmp);
    }
    state.SetItemsProcessed(state.iterations() * 2);
}

static void BM_Deque_Steal(benchmark::State& state) {
    constexpr size_t N = 65536;

    static std::unique_ptr<Deque> deque;
    static uint64_t dummy = 42;

    if (state.thread_index() == 0) {
        deque = std::make_unique<Deque>(1 << 20);

        for (size_t i = 0; i < N * state.threads() + 1; i++) { deque->push(&dummy); }
    }

    uint64_t successes = 0;

    for (auto _ : state) {
        uint64_t* result;
        if (deque->steal(result)) {
            successes++;
        }
        benchmark::DoNotOptimize(result);
    }

    state.SetItemsProcessed(successes);
    state.counters["success_pct"] = benchmark::Counter(
        100.0 * successes / state.iterations(),
        benchmark::Counter::kAvgThreads
    );

    if (state.thread_index() == 0)
        deque.reset();
}

static void BM_Deque_EmptySteal(benchmark::State& state)
{
    Deque deque(1024);

    for (auto _ : state)
    {
        uint64_t* result;
        deque.steal(result);
        benchmark::DoNotOptimize(result);
    }

    state.SetItemsProcessed(state.iterations());
}

BENCHMARK(BM_Deque_EmptySteal)
    ->Unit(benchmark::kNanosecond);

BENCHMARK(BM_Deque_Steal)
    ->Iterations(65536)
    ->ThreadRange(1, 8)
    ->UseRealTime()
    ->Unit(benchmark::kNanosecond);

BENCHMARK(BM_Deque_push_pop)->Unit(benchmark::kNanosecond);