
#ifndef CONCAL_SEQUENTIAL_SELECTION_H
#define CONCAL_SEQUENTIAL_SELECTION_H

#include <concepts>
#include <cstddef>

namespace arcrill {
    struct SequentialSelection {

        explicit SequentialSelection(size_t) noexcept {}

        template<typename Fn> requires (std::invocable<Fn, unsigned>)
        size_t select(size_t self, size_t max, Fn&& fn) {
            for (size_t idx = self + 1; idx < max; ++idx) {
                if (const auto count = fn(idx); count > 0) return count;
            }
            for (size_t idx = 0; idx < self; ++idx) {
                if (const auto count = fn(idx); count > 0) return count;
            }
            return 0;
        }
    };
}

#endif //CONCAL_SEQUENTIAL_SELECTION_H
