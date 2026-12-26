
#ifndef CONCAL_WAIT_CONTEXT_H
#define CONCAL_WAIT_CONTEXT_H

#include <atomic>

namespace arcrill {
    /**
     * @brief Represent an output state of result availability.
     *
     * @details
     *
     * Empty: the output has not been received any signal.
     * Ready: the output is ready for accessing its value.
     * Failed: the output occurred an unexpected error.
     *
     */
    enum class ResultState {
        Empty,
        Ready,
        Failed
    };

    /**
     * @brief Store a helper method for a cooperative waiting
     *
     * @details
     *
     * WaitContext stores a helper_until method from a thread-local worker class, for the purpose of type erasure.
     * helper_until() makes a worker thread execute other tasks until a given atomic result state does change.
     *
     * @see Worker
     */
    struct WaitContext {
        using HelpFn = void (*)(
            void*,
            const std::atomic<ResultState>&
        );

        void* worker; ///> a type erased worker
        HelpFn help; ///> a worker's helper_until() method pointer.
    };

    inline thread_local WaitContext* tls_wait_context = nullptr;
}
#endif //CONCAL_WAIT_CONTEXT_H
