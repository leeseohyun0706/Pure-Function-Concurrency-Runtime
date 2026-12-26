

#ifndef CONCAL_INPUT_H
#define CONCAL_INPUT_H
#include <pure/task/output_ref.h++>

#include <variant>
#include <memory>

namespace arcrill {
    template<typename T>
    class Input {
    private:
        using SlotRef = std::shared_ptr<const OutputSlot<T>>;
        using Source = std::variant<T, SlotRef>;

        Source _source;

    public:
        explicit Input(const OutputRef<T>& source) noexcept : _source(source.slot()) { }
        explicit Input(SlotRef source) noexcept : _source(std::move(source)) {}
        explicit Input(const T& source) noexcept : _source(source) {}

        // If the source is SlotRef, return its value by using read_ready() (because task dependency is managed by DAG, it is not required to wait until ready when the worker tries to resolve the input).
        // Otherwise, return the source.
        const T& resolve() const noexcept {
            if (auto* val = std::get_if<SlotRef>(&_source))
                return (*val)->assume_ready(); // assume_ready() is only once read (whereas OutputSlot::get() wait and read until it's ready, possibly deadlocked).

            return std::get<T>(_source);
        }

        /**
         * @brief Return an error if the source has both a slot type and an error, otherwise nullptr.
         */
        [[nodiscard]] std::exception_ptr error() const noexcept {
            if (auto* slot = std::get_if<SlotRef>(&_source)) return (*slot)->error();
            return nullptr;
        }
    };
}
#endif //CONCAL_INPUT_H
