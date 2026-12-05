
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

