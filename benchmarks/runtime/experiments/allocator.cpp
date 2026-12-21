#include <pure/runtime.h++>
#include "wide.h++"
#include "runtime_runner.h++"


using DefaultAllocatorPolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::Park,
    StealingMode::Bulk,
    RefillMode::Bulk,
    true,
    DefaultAllocator
>;

using PmrSynchronizedPoolAllocatorPolicy = BenchmarkPolicy<
    MPMCTaskQueue,
    IdleStrategy::Park,
    StealingMode::Bulk,
    RefillMode::Bulk,
    true,
    PmrSynchronizedPoolAllocator
>;

BENCHMARK_TEMPLATE(BM_Runtime, DefaultAllocatorPolicy, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();

BENCHMARK_TEMPLATE(BM_Runtime, PmrSynchronizedPoolAllocatorPolicy, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();
