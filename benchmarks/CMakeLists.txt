cmake_minimum_required(VERSION 4.2)

find_package(benchmark CONFIG REQUIRED)

add_executable(unit_bench unit/queue/chase_lev_deque.cpp)
target_include_directories(unit_bench PRIVATE ${PROJECT_SOURCE_DIR}/src/concurrency)
target_link_libraries(unit_bench PRIVATE concal benchmark::benchmark_main)