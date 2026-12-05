

find_package(benchmark CONFIG REQUIRED)

add_executable(queue_benchmark unit/queue/chase_lev_deque.cpp
                            unit/queue/mpmc_queue.cpp)

target_include_directories(queue_benchmark PRIVATE
        ${PROJECT_SOURCE_DIR}/src/concurrency
        ${CMAKE_CURRENT_SOURCE_DIR}/common/
)
target_link_libraries(queue_benchmark PRIVATE concal benchmark::benchmark_main)