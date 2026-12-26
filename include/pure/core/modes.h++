
#ifndef CONCAL_MODES_H
#define CONCAL_MODES_H

namespace arcrill {
    /**
     * @brief states worker's idle strategy when its scheduling task is non-exist.
     */
    enum class IdleStrategy {
        Park,         // default
        SpinThenPark, // spin before park
        Yield,        // use Thread Yield (For special purposes)
      };

    /**
     * @brief indicates worker's stealing behavior when its local queue and the global injection queue
     * are both empty.
     *
     * @details
     * Disabled: disable to steal other worker's tasks.
     * Single: only one task can be stolen.
     * Bulk: more than one tasks can be stolen.
     */
    enum class StealingMode {
        Disabled,
        Single,
        Bulk
      };

    /**
     * @brief declares a refill strategy of the global injection queue.
     *
     * @details
     * Single:
     * Bulk:
     */
    enum class RefillMode {
        Single,
        Bulk
      };

    /**
     * @brief states scheduler's shutdown mode.
     *
     * @details
     * Drain: Wait its scheduler until all tasks completed then shutdown (safety).
     * Cancel: Shutdown by force (Possibly task loss or undefined behaviors).
     */
    enum class ShutdownMode {
        Drain, // Wait until all tasks completed.
        Cancel
    };
}

#endif //CONCAL_MODES_H
