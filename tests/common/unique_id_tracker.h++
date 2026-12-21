
#ifndef CONCAL_UNIQUE_ID_TRACKER_H
#define CONCAL_UNIQUE_ID_TRACKER_H
#include <atomic>
#include <vector>
#include <gtest/gtest.h>

namespace test {

    class UniqueIdTracker {
    private:
        std::vector<std::atomic<unsigned>> _seen;
        std::atomic<unsigned> _invalid{0};
        std::atomic<unsigned> _consumed{0};

    public:
        explicit UniqueIdTracker(size_t n) : _seen(n) {}

        void record(size_t id) noexcept {
            if (id < _seen.size())
                _seen[id].fetch_add(1, std::memory_order_relaxed);
            else
                _invalid.fetch_add(1, std::memory_order_relaxed);
            _consumed.fetch_add(1, std::memory_order_relaxed);
        }

        void verify() const {
            size_t missing = 0;
            size_t duplicated = 0;

            for (const auto& count : _seen) {
                const auto n = count.load(std::memory_order_relaxed);
                missing += (n == 0);
                duplicated += (n > 1);
            }

            EXPECT_EQ(missing, 0);
            EXPECT_EQ(duplicated, 0);
            EXPECT_EQ(_invalid.load(), 0);
            EXPECT_EQ(_consumed.load(), _seen.size());
        }

        bool done() const noexcept { return _consumed.load(std::memory_order_relaxed) >= _seen.size(); }
    };

}
#endif //CONCAL_UNIQUE_ID_TRACKER_H
