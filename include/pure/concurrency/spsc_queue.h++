
#ifndef CONCAL_SPSC_QUEUE_H
#define CONCAL_SPSC_QUEUE_H
#include <atomic>
#include <cassert>
#include <span>
#include <memory>
#include <optional>

namespace arcrill {
    /*
     * Lock-Free Single-Producer Single-Consumer Queue.
     */
    template<typename T, size_t Alignment = 128>
    class SPSCQueue {
    private:

        alignas(Alignment) std::atomic<size_t> _head{0};
        alignas(Alignment) std::atomic<size_t> _tail{0};
        size_t _capacity{0};
        std::unique_ptr<T[]> _buffer;
    public:

        const T* data() const { return &_buffer[0]; }
        explicit SPSCQueue(size_t capacity = 1024) : _capacity(capacity), _buffer(std::make_unique<T[]>(capacity)) {
            assert(capacity > 0 && "Capacity must be greater than 0");
            assert((capacity & (capacity - 1)) == 0 && "Capacity must be a power of 2");
        }
        ~SPSCQueue() = default;

        // Push at index of tail.
        bool push(const T& data) {
            const auto tail = _tail.load(std::memory_order_relaxed);
            const auto head = _head.load(std::memory_order_acquire);

            if (tail - head == _capacity) return false; // Full

            _buffer[tail & (_capacity - 1)] = data;
            _tail.store(tail + 1, std::memory_order_release);
            return true;
        }

        // Pop at index of head
        bool pop(T& data) {
            const auto tail = _tail.load(std::memory_order_acquire);
            const auto head = _head.load(std::memory_order_relaxed);

            if (head == tail) return false; // Empty

            data = std::move(_buffer[head & (_capacity - 1)]); // Take it just easy

            _head.store(head + 1, std::memory_order_release);
            return true;
        }

        bool empty() const noexcept {
            return _head.load(std::memory_order_relaxed) == _tail.load(std::memory_order_relaxed);
        }

        size_t size() const noexcept {
            const auto head = _head.load(std::memory_order_relaxed);
            const auto tail = _tail.load(std::memory_order_relaxed);
            return (tail >= head) ? (tail - head) : 0;
        }
    };
}
#endif //CONCAL_SPSC_QUEUE_H
