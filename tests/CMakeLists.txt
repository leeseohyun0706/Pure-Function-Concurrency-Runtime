
# Package Requirements GTest and nlohmann_json
find_package(GTest CONFIG REQUIRED)

include(GoogleTest)

function(c_add_test name label)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common
            ${PROJECT_SOURCE_DIR}/include/pure/concurrency)
    target_link_libraries(${name} PRIVATE Arcrill GTest::gtest_main concal_concurrency)
    gtest_discover_tests(${name} PROPERTIES LABELS ${label} TIMEOUT 30)
endfunction()

c_add_test(integration_tests integration
        integration/invoke_test.cpp
        integration/dag_execution_test.cpp
        integration/failure_test.cpp
)

c_add_test(stress_tests stress
        stress/massive_dag_test.cpp)

c_add_test(unit_tests unit
        unit/concurrency/mpmc_queue.cpp
        unit/concurrency/chase_lev_deque.cpp
        unit/data/output_slot_test.cpp
)
