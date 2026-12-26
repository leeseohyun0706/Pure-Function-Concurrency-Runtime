
#include <barrier>
#include <gtest/gtest.h>
#include <thread>
#include "unique_id_tracker.h++"
#include "chase_lev_deque.h++"

TEST(ChaseLevDequeTests, BasicLogic) {
    arcrill::ChaseLevDeque<size_t*> deque;
    ASSERT_TRUE(deque.empty());
    deque.push(new size_t(100));
    ASSERT_FALSE(deque.empty());
    size_t* tmp;
    EXPECT_TRUE(deque.try_pop(tmp));
    EXPECT_EQ(*tmp, 100);
    delete tmp;
    ASSERT_TRUE(deque.empty());
}

TEST(ChaseLevDequeTests, LastItemRace) {
    constexpr size_t N = 1 << 14;

    arcrill::ChaseLevDeque<size_t*> deque;
    std::barrier<> sync(2);
    std::vector<size_t> items(N);
    test::UniqueIdTracker tracker(N);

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


TEST(ChaseLevDequeTests, ConcurrentTransfer) {
    constexpr size_t N = 1 << 14;

    arcrill::ChaseLevDeque<size_t*> deque(2);
    std::barrier<> sync(3);
    std::vector<size_t> items(N);
    test::UniqueIdTracker tracker(N);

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