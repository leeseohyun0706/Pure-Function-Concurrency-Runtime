
#ifndef CONCAL_LATENCY_SUMMARY_H
#define CONCAL_LATENCY_SUMMARY_H

#include <pure/core/id.h++>

#include <optional>
#include <cstdint>
#include <vector>


namespace arcrill {
    struct LatencySummary {
        uint64_t samples;

        std::optional<uint64_t> p50;
        std::optional<uint64_t> p90;
        std::optional<uint64_t> p95;
        std::optional<uint64_t> p99;
        std::optional<uint64_t> p999;
    };

    struct WorkerLatencySnapshot {
        WorkerId workerId;
        LatencySummary scheduling;
    };

    struct RuntimeLatencySnapshot {
        LatencySummary scheduling_total;

        std::vector<WorkerLatencySnapshot> workers;
    };

    template<typename Histogram>
    LatencySummary summarize_latency(const Histogram& histogram) {
        auto percentile = [&](unsigned bp) -> std::optional<uint64_t> {
            const auto range = histogram.percentile_bp(bp);

            if (!range)
                return std::nullopt;
            return range->upper;
        };

        return {
            .samples=histogram.count(),
            .p50 = percentile(5000),
            .p90 = percentile(9000),
            .p95 = percentile(9500),
            .p99 = percentile(9900),
            .p999 = percentile(9990)
        };
    }
}
#endif //CONCAL_LATENCY_SUMMARY_H
