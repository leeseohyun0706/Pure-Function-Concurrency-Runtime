

#ifndef CONCAL_OUTPUT_REF_H
#define CONCAL_OUTPUT_REF_H

#include <pure/task/output_slot.h++>
#include <memory>

namespace arcrill {
    class Task;

    template<typename T>
    class OutputRef {
    private:

        using Slot = OutputSlot<T>;

        std::shared_ptr<const Slot> _slot;

        template<typename U>
        friend class Input;
        template<typename Allocator, typename F, typename ...Args>
        friend class PureFuncTask;

        const auto& slot() const noexcept { return _slot; }

    public:

        explicit OutputRef(std::shared_ptr<const Slot> slot) noexcept
        : _slot(std::move(slot))
        {}

        std::shared_ptr<const T> wait_and_get() const {
            return {
                _slot,
                std::addressof(_slot->get())
            };
        }

        const T& operator*() const { return *wait_and_get(); }

        const T& read_ready() const {
            return _slot->read_ready();
        }

        void wait() const { return _slot->wait(); }
    };
}

#endif //CONCAL_OUTPUT_REF_H
