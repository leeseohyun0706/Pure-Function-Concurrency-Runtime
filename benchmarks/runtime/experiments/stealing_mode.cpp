
#include <pure/runtime.h++>
#include "wide.h++"
#include "runtime_runner.h++"


using BulkStealingPolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::Park,
    StealingMode::Bulk
>;

using SingleStealingPolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::Park,
    StealingMode::Single
>;

using NoStealingPolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::Park,
    StealingMode::Disabled
>;


BENCHMARK_TEMPLATE(BM_Runtime, BulkStealingPolicy, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();

BENCHMARK_TEMPLATE(BM_Runtime, SingleStealingPolicy, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();

BENCHMARK_TEMPLATE(BM_Runtime, NoStealingPolicy, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();