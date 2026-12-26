
#ifndef CONCAL_TEST_CASE_H
#define CONCAL_TEST_CASE_H

#include <format>
#include <pure/core/aliases.h++>

using namespace arcrill;

struct RuntimeTestCase {
    uint32_t workers = 4;
    size_t task_count = 1000;
    StealingMode stealing_mode = StealingMode::Bulk;
    uint32_t batch_size = 8;
};

// String formatting overloading for gtest.
inline void PrintTo(const RuntimeTestCase& test_case, std::ostream* os) {
    *os << std::format("RuntimeTestCase{{worker={}, taskN={}, steal={}, batch={}}}",
        test_case.workers,
        test_case.task_count,
        test_case.stealing_mode != StealingMode::Disabled,
        test_case.batch_size
    );
}

#endif //CONCAL_TEST_CASE_H
