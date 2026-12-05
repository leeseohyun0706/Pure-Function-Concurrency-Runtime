
#ifndef CONCAL_CONCURRENT_RUNNER_H
#define CONCAL_CONCURRENT_RUNNER_H

#include <vector>
#include <chrono>
#include <thread>
#include <barrier>

namespace benchmark {


    template<typename Fn>
    struct ThreadGroup {
        size_t count;
        Fn work;
    };

    template<typename ...Groups>
    double measure_concurrent(Groups... groups) {
        using Clock = std::chrono::steady_clock;

        const auto num_threads = (static_cast<size_t>(0) + ... + groups.count);

        const auto participants = static_cast<std::ptrdiff_t>(num_threads+1);

        Clock::time_point begin, end;

        std::barrier start(participants,
            [&]() noexcept {
                begin = Clock::now();
            });

        std::barrier finish(participants,
            [&]() noexcept {
                end = Clock::now();
            });

        std::vector<std::thread> threads;
        threads.reserve(num_threads);

        auto launch = [&](auto& group) {
            for (size_t i = 0; i < group.count; ++i) {
                // To prevent dangling reference for i, it explicitly captures the value of i.
                threads.emplace_back([i, &work=group.work, &start, &finish]() {
                    start.arrive_and_wait();
                    work(i);
                    finish.arrive_and_wait();
                });
            }
        };

        (launch(groups), ...);

        start.arrive_and_wait();
        finish.arrive_and_wait();

        for (auto& thread : threads) thread.join();
        return std::chrono::duration<double>(end - begin).count();
    }


}
#endif //CONCAL_CONCURRENT_RUNNER_H
