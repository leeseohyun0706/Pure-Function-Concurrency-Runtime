
#ifndef CONCAL_TASK_ID_SAMPLING_H
#define CONCAL_TASK_ID_SAMPLING_H

#include <bit>
#include <cstdint>

#include <pure/core/id.h++>

namespace arcrill {
    template<
        uint64_t Rate = 1,
        uint64_t Seed = 0x9E3779B97F4A7C15ULL
    >
    struct TaskIdSampling {
        static_assert(std::has_single_bit(Rate));

        static constexpr uint64_t rate = Rate;
        static constexpr uint64_t seed = Seed;

    private:
        ///> this hash logic is based on SplitMix64 (PRNG as stateless).
        static constexpr uint64_t mix(uint64_t x) noexcept {
            x ^= x >> 30;
            x *= 0xBF58476D1CE4E5B9ULL;

            x ^= x >> 27;
            x *= 0x94D049BB133111EBULL;

            x ^= x >> 31;

            return x;
        }

    public:
        [[nodiscard]]
        static constexpr bool select(TaskId id) noexcept {
            if constexpr (Rate == 1) {
                return true;
            } else {
                return (mix(id._value + Seed) & (Rate - 1)) == 0;
            }
        }
    };
}

#endif //CONCAL_TASK_ID_SAMPLING_H
