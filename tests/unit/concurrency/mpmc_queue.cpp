
#include <barrier>
#include <gtest/gtest.h>
#include <thread>
#include "unique_id_tracker.h++"
#include "mpmc_queue.h++"

TEST(MPMCDequeTests, MPMCConcurrentTransfer) {
    constexpr size_t N = 1 << 5;

    arcrill::MPMCQueue<size_t, 128> deque(N);
    std::barrier<> sync(3);
    std::vector<size_t> items(N);
    test::UniqueIdTracker tracker(N);

    std::thread thief1{[&]() {
        sync.arrive_and_wait();
        while (!tracker.done()) {
            size_t item{0};
            if (deque.try_pop(item)) {
                tracker.record(item);
            } else {
                std::this_thread::yield();
            }
        }
    }};

    std::thread thief2{[&]() {
        sync.arrive_and_wait();
        std::array<size_t, 8> batch{};
        while (!tracker.done()) {
            const auto count = deque.pop_bulk(batch);
            for (size_t i = 0; i < count; ++i) {
                tracker.record(batch[i]);
            }
            if (count == 0) std::this_thread::yield();
        }
    }};

    sync.arrive_and_wait();
    for (size_t i = 0; i < N; ++i) {
        items[i] = i;
        while (!deque.try_push(items[i]));
    }

    while (!tracker.done()) {
        size_t item;
        if (deque.try_pop(item)) {
            tracker.record(item);
        }else {
            std::this_thread::yield();
        }
    }

    thief1.join();
    thief2.join();
    tracker.verify();
    size_t remaining;
    EXPECT_FALSE(deque.try_pop(remaining));
}
