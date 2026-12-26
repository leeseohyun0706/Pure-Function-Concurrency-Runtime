
#ifndef CONCAL_EVENT_SINK_H
#define CONCAL_EVENT_SINK_H
#include <memory>
#include <span>

#include <pure/concurrency/spsc_queue.h++>

namespace arcrill {
    template<typename T>
    class FixedAppendOnlyBuffer {
    private:
        std::unique_ptr<T[]> _buffer;
        size_t _capacity;
        size_t _size{0};
    public:
        explicit FixedAppendOnlyBuffer(size_t capacity = 1024)
        : _buffer(std::make_unique<T[]>(capacity)), _capacity(capacity) {}

        bool push(const T& data) noexcept {
            if (_size >= _capacity) return false;

            _buffer[_size] = data;
            _size++;
            return true;
        }

        const T* data() const noexcept { return &_buffer[0]; }
    };
    /*
     * Use this buffer for each worker to store events without mutex lock because it's local-thread list.
     *
     * Basic Principles
     * - Fixed Capacity
     * - One Object for One Worker Thread
     * - Retain Event Dropped Count
     * - Post Worker-End Readable
     */

    template<typename T>
    class EventSink {
    private:
#ifdef EVENT_SINK_USE_SPSC
        SPSCQueue<T> _buffer;
#else
        FixedAppendOnlyBuffer<T> _buffer;
#endif
        size_t _count{0};
        size_t _dropped{0};

    public:
        explicit EventSink(size_t capacity = 1024)
        : _buffer(capacity) {}

        void record(const T& event) noexcept {
            if (!_buffer.push(event)) ++_dropped;
            else ++_count;
        }

        std::span<const T> events() const noexcept { return {_buffer.data(), _count}; }
        [[nodiscard]] size_t dropped() const noexcept { return _dropped; }
        [[nodiscard]] size_t count() const noexcept { return _count; }

    };
}
#endif //CONCAL_EVENT_SINK_H
