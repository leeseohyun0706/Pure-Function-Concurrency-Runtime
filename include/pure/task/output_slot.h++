
#ifndef CONCAL_OUTPUT_SLOT_H
#define CONCAL_OUTPUT_SLOT_H

#include <pure/task/successor_list.h++>
#include <pure/worker/wait_context.h++>

#include <memory>
#include <exception>
#include <stdexcept>
#include <atomic>
#include <optional>

namespace arcrill {
    template<typename T>
    class OutputSlot {
    private:
        std::optional<T> _slot;
        std::exception_ptr _error;
        std::atomic<ResultState> _state{ResultState::Empty};

        mutable SuccessorList _successors;

        void publish_state(ResultState state) noexcept {
            _state.store(state, std::memory_order_release);
            _state.notify_all();
        }

    public:

        OutputSlot() noexcept = default;

        SuccessorList& successors() const noexcept { return _successors; }
        ResultState state() const noexcept { return _state.load(std::memory_order_acquire); }

        void publish(T slot) {
            if (state() != ResultState::Empty)
                return;
            _slot.emplace(std::move(slot));
            publish_state(ResultState::Ready);
        }

        void wait() const {
            if (state() != ResultState::Empty) [[likely]] { return; }

            // Cooperative waiting
            if (auto* ctx = tls_wait_context) {
                ctx->help(ctx->worker, _state);
                return;
            }

            _state.wait(ResultState::Empty, std::memory_order_acquire);
        }

        /// returns instant slot value or throw error if state is not ready or contains error
        const T& read_ready() const {
            switch (state()) {
                case ResultState::Ready:
                    return *_slot;
                case ResultState::Failed:
                    std::rethrow_exception(_error);
                case ResultState::Empty:
                    throw std::logic_error("Output is not ready");
            }
            throw std::logic_error("Invalid result state");
        }

        /// returns instant slot value or terminate if state is not ready
        const T& assume_ready() const noexcept {
            if (state() != ResultState::Ready) [[unlikely]] {
                std::terminate();
            }
            return *_slot;
        }

        /// sets the exception pointer from the given argument
        void fail(std::exception_ptr e) noexcept {
            if (state() != ResultState::Empty) return;

            _error = std::move(e);
            publish_state(ResultState::Failed);
        }

        /// returns a boolean value whether its state is failed
        bool failed() const noexcept { return _state.load(std::memory_order_acquire) == ResultState::Failed; }

        std::exception_ptr error() const noexcept { return failed() ? _error : nullptr; }

        const T& get() const {
            wait();
            return read_ready();
        }

    };
}


#endif //CONCAL_OUTPUT_SLOT_H
