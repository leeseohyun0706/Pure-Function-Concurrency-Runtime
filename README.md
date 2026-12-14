
# A Concurrency Runtime with DAG Dependancy Management

The concept of this project is a multithread-concurrent runtime, within compile-time branch, for DAG dependence execution, 
designed for highly configurable, reproducible computation, and systematic performance experimentation.



> `study_notes/` contains **personal study notes** that I learn through this project, so it **may not be completed yet** or **may have wrong information**.

### System Requirements
| Name         | Version            |
|--------------|--------------------|
| C++ Compiler | C++20 (LLVM/clang) |
| cmake        | 4.2 or newer       |
| Ninja        | Required           |
| conan        | 2.x                |

### Package Requirements

| Name          | Version |
|---------------|---------|
| spdlog        | 1.17.0  |
| nlohmann_json | 3.12.0  |
| gtest         | 1.18.0  |
| benchmaek     | 1.9.5   |
> A benchmark/1.9.4 occurs a C2y extension error, so uses 1.9.5.

## Installation Setup

**macOS**
> This build was only tested in a macOS m1 environment.
```bash
xcode-select --install    # Apple Clang
brew install cmake ninja  # Build tools
brew install conan        # Package management
conan profile detect --force
```

### CMake Presets

Build configurations are defined in `CmakePresets.json`.

| Preset  | Build Type     | Description                  |
|---------|----------------|------------------------------|
| debug   | Debug          | Development and debugging    |
| release | Release        | Optimized executables        |
| tsan    | RelWithDebInfo | ThreadSanitizer-enable build |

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

    std::cout << "result = " << *e.wait_and_get() << std::endl; // result = 106
    std::cout << "expected = " << ((3 * 3) * (3 * 3)) + ((3 * 3) + (4 * 4)) << std::endl; // expected = 106


    runtime.shutdown();

    return 0;
}
```


## TODO

- Benchmark 
  - [ ] BoundedQueue vs DynamicQueue
  - [ ] std::unique_ptr allocation vs thread-safe memory pool allocation
  - [ ] Cache-Line benchmark with full runtime integration

  - [ ] Create Benchmark metadata structure in the produced json
    - [X] Use a state.counters for writing stats
  - [ ] Create analyzing process in benchmark python script
 - Build
   - [ ] Parameterize compiler's macros
   - [ ] Write build automation scripts
 - Runtime
   - [ ] Compile-time branches so that benchmark could run in different compile-time structures
   - [X] Create a structure for function registration
   - [ ] Function metrics collected by each worker (not for using atomic variables)
   - [ ] Coherence method signature for Queue