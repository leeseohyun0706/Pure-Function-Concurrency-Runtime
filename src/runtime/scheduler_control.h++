
#ifndef CONCAL_SCHEDULER_CONTROL_H
#define CONCAL_SCHEDULER_CONTROL_H
#include <atomic>
#include <stdexcept>

enum class SchedulerState {
    Created,
    Running,
    Draining,
    Stopped
};

class SchedulerControl {
private:
    std::atomic<SchedulerState> _state{SchedulerState::Created};
    std::atomic<uint64_t> _outstanding{0};
public:

    void admit() noexcept {
        _outstanding.fetch_add(1, std::memory_order_release);
        auto s = _state.load(std::memory_order_acquire);

        if (s != SchedulerState::Running) {
            retire();
            // throw std::runtime_error("Scheduler is not running");
            std::terminate();
        }
    }

    void retire() noexcept {
        if (_outstanding.fetch_sub(1, std::memory_order_release) == 1)
            _outstanding.notify_all();
    }

    void wait_all() const noexcept {
        auto n = _outstanding.load(std::memory_order_acquire);

        while (n != 0) {
            _outstanding.wait(n, std::memory_order_acquire);
            n = _outstanding.load(std::memory_order_acquire);
        }
    }

    void wait_until_drained() noexcept {
        auto expected = SchedulerState::Running;

        if (!_state.compare_exchange_strong(expected, SchedulerState::Draining, std::memory_order_seq_cst))
            return;

        wait_all();
    }

    SchedulerState state() const noexcept { return _state.load(std::memory_order_acquire); }

    void mark_started() noexcept { _state.store(SchedulerState::Running, std::memory_order_release); }
    void mark_stopped() noexcept { _state.store(SchedulerState::Stopped, std::memory_order_release); }

    uint64_t outstanding() const noexcept { return _outstanding.load(std::memory_order_relaxed); }
};

#endif //CONCAL_SCHEDULER_CONTROL_H
