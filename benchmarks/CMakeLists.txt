

find_package(benchmark CONFIG REQUIRED)

add_executable(queue_benchmark unit/queue/chase_lev_deque.cpp
                            unit/queue/mpmc_queue.cpp)

target_include_directories(queue_benchmark PRIVATE
        ${PROJECT_SOURCE_DIR}/include/pure/concurrency
        ${CMAKE_CURRENT_SOURCE_DIR}/common/
)
target_link_libraries(queue_benchmark PRIVATE Arcrill benchmark::benchmark_main)


add_executable(runtime_benchmark
        runtime/experiments/injection_queue.cpp
        runtime/experiments/idle_strategy.cpp
        runtime/experiments/stealing_mode.cpp
        runtime/experiments/allocator.cpp
)

target_include_directories(runtime_benchmark PRIVATE
        ${PROJECT_SOURCE_DIR}/include/pure/concurrency
        ${CMAKE_CURRENT_SOURCE_DIR}/common/
        ${CMAKE_CURRENT_SOURCE_DIR}/runtime/common/
        ${CMAKE_CURRENT_SOURCE_DIR}/runtime/workloads/
)

target_link_libraries(runtime_benchmark PRIVATE Arcrill benchmark::benchmark_main)