
#include <pure/runtime.h++>
#include "wide.h++"
#include "runtime_runner.h++"


using MPMCInjection = BenchmarkPolicy<
    MPMCTaskQueue
>;

using MutexInjection = BenchmarkPolicy<
    FixedMutexTaskQueue
>;


BENCHMARK_TEMPLATE(BM_Runtime, MPMCInjection, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();

BENCHMARK_TEMPLATE(BM_Runtime, MutexInjection, WideWorkload)
    ->Apply(StandardArguments)
    ->UseRealTime();
