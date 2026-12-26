
#ifndef CONCAL_INSTRUMENTATION_CLOCK_H
#define CONCAL_INSTRUMENTATION_CLOCK_H

#include <chrono>
#include <cstdint>

namespace arcrill {
    struct InstrumentationClock {
        using Clock = std::chrono::steady_clock;

        static uint64_t now_ns() noexcept {
            const auto now = Clock::now();

            return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(now.time_since_epoch()).count());
        }
    };
}

#endif //CONCAL_INSTRUMENTATION_CLOCK_H
