
#ifndef CONCAL_WORKER_SIGNAL_H
#define CONCAL_WORKER_SIGNAL_H
#include <atomic>

namespace arcrill {
    /**
     * @brief manages a worker's signal handling both a behavior of blocking and waking up.
     */
    class WorkerSignal {
    private:
        std::atomic<uint64_t> _epoch{0};

    public:
        /// returns a current value of _epoch.
        uint64_t snapshot() const noexcept { return _epoch.load(std::memory_order_acquire); }

        /// sends a signal to the other workers so that these workers are waking up.
        void notify_one() noexcept { _epoch.fetch_add(1, std::memory_order_release); _epoch.notify_one(); }
        void notify_all() noexcept { _epoch.fetch_add(1, std::memory_order_release); _epoch.notify_all(); }

        /// blocking a current worker until a global _epoch in the scheduler changes.
        void wait(const uint64_t old) const noexcept { _epoch.wait(old, std::memory_order_acquire); }
    };
}

#endif //CONCAL_WORKER_SIGNAL_H
