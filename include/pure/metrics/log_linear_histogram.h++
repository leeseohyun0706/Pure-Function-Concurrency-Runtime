
#ifndef CONCAL_LOG_LINEAR_HISTOGRAM_H
#define CONCAL_LOG_LINEAR_HISTOGRAM_H

#include <array>
#include <bit>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace arcrill {
    template<unsigned PrecisionBits = 6>
    class LogLinearHistogram {
    private:
        using U = uint64_t;

        static_assert(PrecisionBits >= 1 && PrecisionBits <= 10);

        static constexpr size_t K = size_t{1} << PrecisionBits;

    public:
        static constexpr size_t bucket_count = (65 - PrecisionBits) * K;

        struct Range {
            U lower;
            U upper;
        };

    private:
        std::array<U, bucket_count> _buckets{};
        U _count{0};

        static constexpr size_t index(U ns) noexcept {
            if (ns < K)
                return ns;

            const auto shift = std::bit_width(ns) - 1 - PrecisionBits;
            return shift * K + (ns >> shift);
        }

        static constexpr Range bounds(size_t i) noexcept {
            if (i < K)
                return {i, i + 1};

            const auto shift = i / K - 1;
            const U lower = U{i - shift * K} << shift;
            const U upper = lower + ((U{1} << shift));

            return {lower, upper};
        }

    public:

        void record(U ns) noexcept {
            ++_buckets[index(ns)];
            ++_count;
        }

        void merge(const LogLinearHistogram& other) noexcept {
            for (size_t i = 0; i < bucket_count; ++i)
                _buckets[i] += other._buckets[i];

            _count += other._count;
        }

        void reset() noexcept {
            _buckets.fill(0);
            _count = 0;
        }

        U count() const noexcept {
            return _count;
        }

        std::optional<Range> percentile_bp(unsigned bp) const noexcept {
            if (_count == 0 || bp == 0 || bp > 10000)
                return std::nullopt;

            const U rank = (_count / 10000) * bp + ((_count % 10000) * bp + 9999) / 10000;

            U cum{0};

            for (size_t i = 0; i < bucket_count; ++i) {
                cum += _buckets[i];

                if (cum >= rank)
                    return bounds(i);
            }
            return std::nullopt;
        }

        auto p50() const noexcept {
            return percentile_bp(5000);
        }

        auto p99() const noexcept {
            return percentile_bp(9900);
        }

        auto p999() const noexcept {
            return percentile_bp(9990);
        }
    };
}
#endif //CONCAL_LOG_LINEAR_HISTOGRAM_H
