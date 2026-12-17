#include <pure/runtime.h++>
#include "wide.h++"
#include "runtime_runner.h++"


using YieldIdlePolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::Yield
>;

using SpinThenParkIdlePolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::SpinThenPark
>;

using ParkIdlePolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::Park
>;


BENCHMARK_TEMPLATE(BM_Runtime, ParkIdlePolicy, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();

BENCHMARK_TEMPLATE(BM_Runtime, YieldIdlePolicy, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();

BENCHMARK_TEMPLATE(BM_Runtime, SpinThenParkIdlePolicy, WideWorkload)
    ->Apply(SpinArguments)
    ->UseRealTime();
