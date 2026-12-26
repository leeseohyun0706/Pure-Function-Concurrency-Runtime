// #include <gtest/gtest.h>
#include <fstream>
#include <random>

#include "math_fixture.h++"
#include "pure/runtime.h++"

using namespace arcrill;

TEST_P(RuntimeMatrixFixture, TaskIndependency) {
    const auto n = GetParam().task_count;

    const auto square = runtime->func_register(
        [](size_t x) {
            return x * x;
        }
    );

    runtime->start();

    auto outputs = util::map_range(0, n, [&](size_t i) {
        return runtime->invoke(square, i);
    });

    for (uint64_t i = 0; i < n; ++i) {
        ASSERT_EQ(*outputs[i].wait_and_get(), i * i)
            << "Task index: " << i;
    }
}

TEST(IntegrationTests, EmptyFuncCall) {

    Runtime<> runtime;
    auto fn = runtime.func_register([]() { return 8; });

    runtime.start();

    auto y = runtime.invoke(fn);
    EXPECT_EQ(*y, 8);

    runtime.shutdown();
}
/*
 * Testing N amounts of x^2 tasks through runtime and verify correctness.
 */
TEST_P(RuntimeMatrixFixture, IndependentTasksReturnCorrectValue) {
    const auto count = GetParam().task_count;

    const auto square = runtime->func_register([](double x) { return x * x; });

    runtime->start();
    auto outputs = util::map_range(0, count, [&](size_t i) {
        return runtime->invoke(square, static_cast<double>(i));
    });

    for (int i = 0; i < count; ++i) {
        SCOPED_TRACE(i);

        const double x = i;
        // x^2 = x^2
        EXPECT_DOUBLE_EQ(*outputs[i].wait_and_get(), x * x);
    }

}


uint64_t fib_sequential(uint64_t n) {
    if (n <= 1) return n;

    return fib_sequential(n - 1) + fib_sequential(n - 2);
}

TEST_F(RuntimeFixture, Fibbonacci) {

    PureFunc<uint64_t(uint64_t)> fib = runtime.func_register([&](uint64_t n)  {
        if (n <= 1)
            return n;
        // To prevent a deadlock from recursive, I applied cooperative waiting.
        auto a = runtime.invoke(fib, n - 1);
        auto b = runtime.invoke(fib, n - 2);
        return *a + *b;
    });

    runtime.start();

    auto res = runtime.invoke(fib, 10);

    EXPECT_EQ(*res, fib_sequential(10));

}

/*
 * Testing if a task in lambda function works
 */
TEST_F(RuntimeFixture, OutputRefLifeTime) {
    auto square = runtime.func_register([](double x) { return x * x; });
    runtime.start();
    auto result = [&] {
        auto tmp = runtime.invoke(square, 5.0);
        return tmp;
    }();

    EXPECT_DOUBLE_EQ(*result.wait_and_get(), 25.0);

}


uint64_t compute(uint64_t x, uint32_t iterations) {
    for (uint32_t i = 0; i < iterations; ++i) {
        x = x * 6364136223846793005ULL + 1;
    }
    return x;
}

TEST_F(RuntimeFixture, Granuly) {
    auto func = runtime.func_register(compute);
    runtime.start();

    std::vector<OutputRef<uint64_t>> outputs;
    for (uint32_t i = 0; i < 10; ++i) {
        auto r = runtime.invoke(func, i, i * 5);
        outputs.push_back(r);
    }

    for (uint32_t i = 0; i < 10; ++i) {
        SCOPED_TRACE(i);

        EXPECT_EQ(
            *outputs[i].wait_and_get(),
            compute(i, i * 5)
        );
    }
}

TEST_F(RuntimeFixture, NoArgumentFunction) {
    auto non_args = runtime.func_register([]() {
        return 800;
    });
    runtime.start();
    auto res = runtime.invoke(non_args);
    EXPECT_EQ(*res.wait_and_get(), 800);
}

TEST_F(DoubleFixture, MonteCarloReduction) {

    constexpr long long N = 10'000;
    constexpr uint64_t seed = 42;

    std::mt19937_64 gen(seed);
    std::uniform_real_distribution<double> dist(-1.0, 1.0);


    auto calc = runtime.func_register(
        [](double x, double y) -> uint64_t {
                return x * x + y * y <= 1.0 ? 1 : 0;
            });

    auto sum = runtime.func_register(
            [](uint64_t a, uint64_t b) { return a + b; }
    );

    uint64_t expected = 0;

    runtime.start();

    auto outputs = util::map_range(0, N, [&](uint64_t i) {
        double x = dist(gen);
        double y = dist(gen);
        expected += (x * x + y * y <= 1.0);
        return runtime.invoke(calc, x, y);
    });
    const auto result = util::reduce(runtime, sum, outputs);

    EXPECT_EQ(*result, expected);
}



INSTANTIATE_TEST_SUITE_P(
  Configuration,
  RuntimeMatrixFixture,
  ::testing::Values(
   RuntimeTestCase{1, 1000, StealingMode::Disabled, 1},
   RuntimeTestCase{2, 1000, StealingMode::Bulk, 1},
   RuntimeTestCase{4, 1000, StealingMode::Single, 8},
   RuntimeTestCase{8, 1000, StealingMode::Bulk, 8},
   RuntimeTestCase{4, 1000, StealingMode::Disabled, 8},
   RuntimeTestCase{4, 1000, StealingMode::Bulk, 32}
  )
);

// INSTANTIATE_TEST_SUITE_P(Sizes, RuntimeParamFixture, ::testing::Values(1, 10, 1000));