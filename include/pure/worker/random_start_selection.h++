
#ifndef CONCAL_RANDOM_START_SELECTION_H
#define CONCAL_RANDOM_START_SELECTION_H
#pragma once

#include <cstdint>
#include <cassert>
#include <concepts>

namespace arcrill {
    class SplitMix64Rng {
    private:
        uint64_t _state;

    public:
        explicit constexpr SplitMix64Rng(uint64_t seed) noexcept
            : _state(seed) {}

        [[nodiscard]]
        constexpr uint64_t next() noexcept {
            uint64_t z =
                (_state += 0x9E3779B97F4A7C15ULL);

            z = (z ^ (z >> 30)) *
                0xBF58476D1CE4E5B9ULL;

            z = (z ^ (z >> 27)) *
                0x94D049BB133111EBULL;

            return z ^ (z >> 31);
        }

        [[nodiscard]]
        constexpr uint32_t bounded(uint32_t bound) noexcept {
            assert(bound > 0);

            const uint64_t x = next() >> 32;

            return static_cast<uint32_t>(
                (x * bound) >> 32
            );
        }
    };

    class RandomStartSelection {
    private:
        /**
         * Worker local rng for stateful.
         */
        SplitMix64Rng _rng;

    public:

        explicit RandomStartSelection(uint64_t seed) noexcept : _rng(seed) {}

        template<typename Fn> requires (std::invocable<Fn, unsigned>)
        size_t select(size_t self, size_t max, Fn&& fn) {
            if (max <= 1) return 0;

            const auto candidates = max - 1;

            size_t rank = _rng.bounded(static_cast<uint32_t>(candidates));

            for (size_t i = 0; i < candidates; ++i) {
                const auto victim = rank + (rank >= self);

                if (const auto count = fn(victim); count > 0) return count;

                if (++rank == candidates) rank = 0;
            }
            return 0;
        }
    };
}
#endif //CONCAL_RANDOM_START_SELECTION_H
