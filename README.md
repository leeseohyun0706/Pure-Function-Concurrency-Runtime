
## Arcrill : An experimental C++20 task runtime for dependency-driven parallel execution and scheduling study


This project is a configurable concurrency runtime that constructs task dependency graphs from 
function invocations and schedules tasks as their input become available.

It provides a framework for studying how scheduling policies, concurrent data structures,
memory allocation strategies, and workload characteristics affect parallel execution performance.

The project explores several topics:
* Performance of bulk work stealing and single-task stealing.
* Scheduler scalability from task granularity.
* Contention level that an MPMC queue outperforms a mutex-based queue.
* Scheduler effects on changing worker idle strategies.
* Memory allocation that affects the execution costs.

By keeping the interface and workload consistent across experiments,
it enables individual runtime components to be evaluated under comparable conditions.

## Architecture

The runtime is organized with three core responsibilities.
- Task dependency management
- Task scheduling across workers
- Parallel execution

### Dependency Management
Each function invocation creates a `PureFuncTask` task and returns an `OutputRef<T>`. 
Passing an output reference as an argument to another invocation establishes a dependency between the corresponding tasks.

Each task maintains an atomic pending dependency counter. 
The counter is initialized to one in order to prevent premature scheduling while dependencies are being attached.

- Attaching an unresolved dependency as an argument increments the counter.
- Completing a predecessor decrements the counter.
- Sealing a task releases the initial guard by decrementing the counter.
- A transition from one to zero makes the task eligible for scheduling.

A task waiting for its predecessors does not occupy a worker thread or require repeated polling of its dependency.

#### Task Placement
Ready tasks are placed according to the execution context in which they become ready.
- Tasks made ready by an external thread enter the global injection queue.
- Tasks made ready by a worker belonging to the same scheduler enter that worker's local deque.

#### Task Acquisition
Workers search for executable tasks in the following order.
1. Pop a task from the local deque.
2. Refill from the global injection queue.
3. Attempt to steal from another worker if enabled.
4. Apply the configured idle strategy if no work is available.

The scheduler supports both single-task and bulk transfers. 
In bulk mode, a worker executes the first acquired task and places the remaining tasks into its local deque.

#### Cooperative Waiting
When a worker waits for an unresolved output, 
it can continue executing other available tasks until the requested result becomes available.

## Installation

### System Requirements
| Name         | Version            |
|--------------|--------------------|
| C++ Compiler | C++20 (LLVM/clang) |
| cmake        | 4.2 or newer       |
| Ninja        | Required           |
| conan        | 2.x                |

### Package Requirements

Managed automatically via Conan (`conandata.yml` and `conan\_provider.cmake`):

| Name          | Version |
|---------------|---------|
| spdlog        | 1.17.0  |
| nlohmann_json | 3.12.0  |
| gtest         | 1.18.0  |
| benchmark     | 1.9.5   |

> A benchmark/1.9.4 triggers a C2y extension error on the toolchain, so 1.9.5 is used.

## Installation Setup

**macOS**
This build has been tested on macOS M1 with LLVM Clang

```bash
xcode-select --install    # Apple Clang
brew install cmake ninja  # Build tools
brew install conan        # Package management
conan profile detect --force
```

### CMake Presets

Build configurations are defined in `CMakePresets.json`.

| Preset  | Build Type     | Description                                |
|---------|----------------|--------------------------------------------|
| debug   | Debug          | Development and debugging                  |
| release | Release        | Optimized executables                      |
| tsan    | RelWithDebInfo | ThreadSanitizer-enable build (FFF_TSAN=ON) |

Make sure that the preset list is available.
```bash
cmake --list-presets
cmake --build --list-presets
ctest --list-presets
```

## Build With Configuration

### Debug Build

```bash
cmake --preset debug
cmake --build --preset debug
```

### Release Build

```bash
cmake --preset release
cmake --build --preset release
```

### ThreadSanitizer Build

```bash
cmake --preset tsan
cmake --build --preset tsan
```

## Tests

Tests are implemented using `GoogleTest` and executed through `CTtest`.
> Make sure the corresponding build preset has been built before running tests.

```bash
ctest --preset debug
ctest --preset release
ctest --preset tsan
```

## Benchmark

## Quick Example

```cpp
#include <pure/runtime.h++>
#include <iostream>

using namespace arcrill;

// Registered functions are expected to be pure.
// Purity is not validated by the runtime.
double square(double x) { return x * x; }
double add(double a, double b) { return a + b; }


int main() {
    Runtime runtime;

    const auto pure_square = runtime.func_register(square);
    const auto pure_add = runtime.func_register(add);

    const auto pure_square_lambda = runtime.func_register([](double x) {
        return x * x;
    });
    
    const auto pure_add_lambda = runtime.func_register([](double a, double b) {
        return a + b;
    });

    runtime.start();

    auto a = runtime.invoke(pure_square, 3.0); // 3 ^ 2
    auto b = runtime.invoke(pure_square, 4.0); // 4 ^ 2

    auto c = runtime.invoke(pure_square_lambda, a); // (3 ^ 2) ^ 2
    auto d = runtime.invoke(pure_add_lambda, a, b); // (3 ^ 2) + (4 ^ 2)

    auto e = runtime.invoke(pure_add, c, d); // ((3 ^ 2) ^ 2) + ((3 ^ 2) + (4 ^ 2))

    std::cout << "result = " << *e << std::endl; // result = 106
    std::cout << "expected = " << ((3 * 3) * (3 * 3)) + ((3 * 3) + (4 * 4)) << std::endl; // expected = 106


    runtime.shutdown();

    return 0;
}
```

Each invocation (`runtime.invoke()`) returns an `OutputRef<T>` that can be passed directly to subsequent invocations.

The runtime automatically establishes dependencies between tasks. Independent tasks can execute concurrently, 
while dependent tasks become eligible for execution once their dependencies are resolved.
## Compile-Time Policy Customization

`Runtime<Policy>` is parameterized by a `Policiable` policy type (defaulting to `PolicyConfiguration`).
Instead of paying for runtime branches in hot paths, policies select queue types and execution strategies
at compile time, allowing it to run controlled A/B benchmarks without runtime overhead from configuration branches.

Define a struct that inherits from `PolicyConfiguration` and override only the members its runtime wants to change.

```c++
#include <pure/runtime.h++>

struct ExperimentalPolicy : arcrill::PolicyConfiguration {
    using InjectionQueueT = MPMCTaskQueue;

    static constexpr auto idle_strategy = IdleStrategy::Park;
    static constexpr auto stealing_mode = StealingMode::Bulk;
    static constexpr auto refill_mode = RefillMode::Bulk;
    
    using VictimSelectionT = SequentialSelection;

    static constexpr bool logging_enable = false;
    static constexpr bool tracing_enable = false;
    static constexpr bool stats_enable = true;
    static constexpr bool latency_enable = true;
};

int main() {
    Runtime<ExperimentalPolicy> runtime;
    runtime.start();
    ...
    runtime.shutdown();
}
```

> Note: Compile-time toggles (logging_enable and tracing_enable) control whether code paths are compiled in,
> while `RuntimeConfiguration` (environment variables) controls runtime parameters such as worker count, batch size, and log levels.

### Compile-Time Configurable Policy Options

| Member                     | Type/Options                                                                              | Description                                                          | 
|----------------------------|-------------------------------------------------------------------------------------------|----------------------------------------------------------------------|
| `InjectionQueueT`          | `MPMCTaskQueue`<br/> `FixedMutexTaskQueue`                                                | Implementation of global injection queue                             |
| `injection_queue_capacity` | `size_t` satisfiying a power of two                                                       | Capacity of the primary global injection queue                       |
| `idle_strategy`            | `IdleStrategy::Park` (default)<br/>`IdleStrategy::Yield`<br/>`IdleStrategy::SpinThenPark` | Worker behavior when no local, global, or stolen tasks are available |
| `stealing_mode`            | `StealingMode::Bulk` (default)<br/>`StealingMode::Single`<br/>`StealingMode::Disabled`    | Work-stealing behavior across worker deques                          |
| `refill_mode`              | `RefillMode::Bulk` (default)<br/>`RefillMode::Single`                                     | How workers refill from the global injection queue                   |
| `logging_enable`           | `bool`                                                                                    |                                                                      |
| `tracing_enable`           | `bool`                                                                                    |                                                                      |
| `stats_enable`             | `bool`                                                                                    |                                                                      |



#
> `study_notes/` contains **personal study notes** that I learn through this project, so it **may not be completed yet** or **may have wrong information**.

## TODO

- Test
  - [X] Create concurrency transfer tests for ChaseLevDeque and MPMCQueue
  - [ ] Create concurrency transfer tests for MutexQueue
- Benchmark 
  - [ ] std::unique_ptr allocation vs thread-safe memory pool allocation
  - [ ] Cache-Line benchmark with full runtime integration
  - [ ] Create custom Benchmark metadata structure in the produced json (Custom reporter for GoogleBenchmark)
  - [X] Use a state.counters for writing stats
  - [ ] Create analyzing process in benchmark python script
  - [ ] Benchmark between lock-free queue and mutex queue
 - Build
   - [ ] Parameterize compiler's macros
   - [ ] Write build automation scripts
 - Runtime
   - [X] Compile-time branches so that benchmark could run in different compile-time structures
   - [X] Create a structure for function registration
   - [ ] Function metrics collected by each worker (not for using atomic variables)
   - [ ] Coherence method signature for Queue
   - [ ] Make ChaseLevDeque's pop_bulk() to conduct only one-time CAS operation
   - [ ] Put all apis into namespace arcrill
 - Documentation
   - [ ] Make `docs/architecture.md`