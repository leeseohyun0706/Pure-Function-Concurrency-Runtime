
#ifndef CONCAL_SCHEDULER_CONTROL_H
#define CONCAL_SCHEDULER_CONTROL_H
#include <atomic>
#include <exception>

namespace arcrill {
    /**
     * @brief indicate its scheduler's state
     *
     * @details
     *
     * Created: this scheduler's state have not yet changed and is ready to run.
     * Running: this scheduler is running.
     * Draining: this scheduler is draining until all tasks are completed.
     * Stopped: this scheduler is already stopped.
     */
    enum class SchedulerState {
        Created,
        Running,
        Draining,
        Stopped
    };

    /**
     * @brief manage a scheduler's state and behavior
     */
    class SchedulerControl {
    private:
        /**
         * An atomic state variable for SchedulerState.
         * TODO: Assess whether _state should be an atomic variable.
         */
        std::atomic<SchedulerState> _state{SchedulerState::Created};
        std::atomic<uint64_t> _outstanding{0};
    public:

        ///> by adding _outstanding, it roles that there is new task in its scheduler.
        void admit() noexcept {
            _outstanding.fetch_add(1, std::memory_order_release);
            auto s = _state.load(std::memory_order_acquire);

            if (s != SchedulerState::Running) {
                retire();
                // Undefined Behavior
                std::terminate();
            }
        }

        ///> by subtracting __outstanding, it roles that a task was completed in its scheduler.
        void retire() noexcept {
            if (_outstanding.fetch_sub(1, std::memory_order_release) == 1)
                _outstanding.notify_all();
        }

        ///> wait until all tasks in its scheduler being completed.
        void wait_all() const noexcept {
            auto n = _outstanding.load(std::memory_order_acquire);

            while (n != 0) {
                _outstanding.wait(n, std::memory_order_acquire);
                n = _outstanding.load(std::memory_order_acquire);
            }
        }

        /**
         * @brief change a state to the Draining mode, then wait until all tasks in its scheduler being completed.
         * @details
         * @invariant Policy::shutdown_mode should be Draining.
         */
        void wait_until_drained() noexcept {
            auto expected = SchedulerState::Running;

            if (!_state.compare_exchange_strong(expected, SchedulerState::Draining, std::memory_order_seq_cst))
                return;

            wait_all();
        }
        /** returns a snapshot state of its scheduler's state */
        SchedulerState state() const noexcept { return _state.load(std::memory_order_acquire); }
        /** sets its scheduler's state as started */
        void mark_started() noexcept { _state.store(SchedulerState::Running, std::memory_order_release); }
        /** sets its scheduler's state as stopped */
        void mark_stopped() noexcept { _state.store(SchedulerState::Stopped, std::memory_order_release); }
        /** returns a snapshot value of outstanding counter */
        uint64_t outstanding() const noexcept { return _outstanding.load(std::memory_order_relaxed); }
    };
}
#endif //CONCAL_SCHEDULER_CONTROL_H
