
# A Concurrency Runtime with DAG Dependency Management


A C++20 multithreaded concurrency runtime with compile-time policy branching for DAG dependency execution, 
designed for highly configurable, reproducible computation and systematic performance experimentation.



> `study_notes/` contains **personal study notes** that I learn through this project, so it **may not be completed yet** or **may have wrong information**.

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

## Quick Example

```cpp
#include <pure/runtime.h++>
#include <iostream>


// Note that only pure functions can be applied in the runtime.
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

## Compile-Time Policy Customization

`Runtime<Policy>` is parameterized by a `Policiable` policy type (defaulting to `PolicyConfiguration`).
Instead of paying for runtime branches in hot paths, policies select queue types and execution strategies
at compile time, allowing it to run controlled A/B benchmarks without runtime overhead from configuration branches.

Define a struct that inherits from `PolicyConfiguration` and override only the members its runtime wants to change.

```c++
#include <pure/runtime.h++>

struct BenchmarkPolicy : PolicyConfiguration {
    using InjectionQueueT = MPMCTaskQueue;

    static constexpr auto idle_strategy = IdleStrategy::Park;
    static constexpr auto stealing_mode = StealingMode::Bulk;
    static constexpr auto refill_mode = RefillMode::Bulk;

    static constexpr bool logging_enable = false;
    static constexpr bool tracing_enable = false;
    static constexpr bool stats_enable = true;
};

int main() {
    Runtime<BenchmarkPolicy> runtime;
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
| `InjectionQueueT`          | `MPMCTaskQueue`<br/> `FixedMutexTaskQueue`                                                | Implememtation of global injection queue                             |
| `injection_queue_capacity` | `size_t` satisfiying a power of two                                                       | Capacity of the primary global injection queue                       |
| `idle_strategy`            | `IdleStrategy::Park` (default)<br/>`IdleStrategy::Yield`<br/>`IdleStrategy::SpinThenPark` | Worker behavior when no local, global, or stolen tasks are available |
| `stealing_mode`            | `StealingMode::Bulk` (default)<br/>`StealingMode::Single`<br/>`StealingMode::Disabled`    | Work-stealing behavior across worker deques                          |
| `refill_mode`              | `RefillMode::Bulk` (default)<br/>`RefillMode::Single`                                     | How workers refill from the global injection queue                   |
| `logging_enable`           | `bool`                                                                                    |                                                                      |
| `tracing_enable`           | `bool`                                                                                    |                                                                      |
| `stats_enable`             | `bool`                                                                                    |                                                                      |

## TODO

- Test
  - [X] Create concurrency transfer tests for ChaseLevDeque and MPMCQueue
  - [ ] Create concurrency transfer tests for MutexQueue
- Benchmark 
  - [ ] std::unique_ptr allocation vs thread-safe memory pool allocation
  - [ ] Cache-Line benchmark with full runtime integration
  - [ ] Create custom Benchmark metadata structure in the produced json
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