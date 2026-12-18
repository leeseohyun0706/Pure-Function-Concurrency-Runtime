
#include <barrier>
#include <gtest/gtest.h>
#include <thread>
#include "concurrency/chase_lev_deque.h++"

// Basic logic test for ChaseLevDeque
// Push something for one time and pop, and then check whether it's empty.
TEST(DequeTests, BasicLogic) {
    ChaseLevDeque<size_t*> deque;
    ASSERT_TRUE(deque.empty());
    deque.push(new size_t(100));
    ASSERT_FALSE(deque.empty());
    size_t* tmp;
    deque.try_pop(tmp);
    delete tmp;
    ASSERT_TRUE(deque.empty());
}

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

TEST(DequeTests, LastItemRace) {

    constexpr size_t N = 10000;

    ChaseLevDeque<size_t*> deque;
    std::barrier<> sync(2);
    std::vector<size_t> items(N);
    UniqueIdTracker tracker(N);

    std::thread thief{[&]() {
        for (size_t i = 0; i < N; ++i) {
            sync.arrive_and_wait();

            size_t* item = nullptr;
            if (deque.steal(item)) {
                const auto n = item ? *item : N;
                tracker.record(n);
            }

            sync.arrive_and_wait();
        }
    }};

    for (size_t i = 0; i < N; ++i) {
        items[i] = i;
        deque.push(&items[i]);
        sync.arrive_and_wait();

        size_t* item = nullptr;
        if (deque.try_pop(item)) {
            const auto n = item ? *item : N;
            tracker.record(n);
        }
        sync.arrive_and_wait();
    }

    thief.join();

    tracker.verify();

}

TEST(DequeTests, ConcurrentTransfer) {
    constexpr size_t N = 10000;

    ChaseLevDeque<size_t*> deque(2);
    std::barrier<> sync(3);
    std::vector<size_t> items(N);
    UniqueIdTracker tracker(N);

    std::thread thief1{[&]() {
        sync.arrive_and_wait();
        while (!tracker.done()) {
            size_t* item{nullptr};

            if (deque.steal(item)) {
                const auto n = item ? *item : N;
                tracker.record(n);
            } else {
                std::this_thread::yield();
            }
        }
    }};

    std::thread thief2{[&]() {
        sync.arrive_and_wait();

        std::array<size_t*, 8> batch{};

        while (!tracker.done()) {
            const auto count = deque.steal_bulk(batch);
            for (size_t i = 0; i < count; ++i) {
                tracker.record(batch[i] ? *batch[i] : N);
            }
            if (count == 0) std::this_thread::yield();
        }
    }};

    sync.arrive_and_wait();

    for (size_t i = 0; i < N; ++i) {
        items[i] = i;
        deque.push(&items[i]);

        if (i % 4 == 0) {
            size_t* item{nullptr};
            if (deque.try_pop(item))
                tracker.record(item ? *item : N);
        }
    }

    while (!tracker.done()) {
        size_t* item{nullptr};
        if (deque.try_pop(item))
            tracker.record(item ? *item : N);
        else
            std::this_thread::yield();
    }

    thief1.join();
    thief2.join();

    tracker.verify();

    size_t* remaining{nullptr};
    EXPECT_FALSE(deque.try_pop(remaining));
}