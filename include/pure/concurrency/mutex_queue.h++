
#ifndef CONCAL_MUTEX_QUEUE_H
#define CONCAL_MUTEX_QUEUE_H
#include <mutex>
#include <condition_variable>
#include <queue>
#include <cassert>
#include <span>

namespace arcrill {
    template<typename T, size_t Alignment>
    class CircularQueue {
    private:
        alignas(Alignment) std::unique_ptr<T[]> _buffer;

        size_t _capacity;
        size_t _front;
        size_t _rear;
        size_t _size;

        constexpr size_t mask() const noexcept { return _capacity - 1; }


        T front() const noexcept {
            return _buffer[_front];
        }

    public:

        explicit CircularQueue(const size_t capacity = 1024)
        : _buffer(std::make_unique<T[]>(capacity)),
        _capacity(capacity),
        _front(0),
        _rear(-1),
        _size(0) {
            assert((_capacity >= 2) && ((_capacity & (_capacity - 1)) == 0));
        }

        [[nodiscard]] bool empty() const noexcept {
            return _size == 0;
        }
        [[nodiscard]] size_t size() const noexcept { return _size; }
        [[nodiscard]] size_t capacity() const noexcept { return _capacity; }
        [[nodiscard]] bool full() const noexcept { return _size >= _capacity; }


        bool try_pop(T& out) noexcept {
            if (empty()) {
                return false;
            }
            out = std::move(front());
            _front = (_front + 1) & mask();
            _size--;
            return true;
        }

        bool try_push(const T& data) noexcept {
            if (full()) {
                return false;
            }
            _rear = (_rear + 1) & mask();
            _buffer[_rear] = data;
            _size++;
            return true;
        }

    };


    template <typename T, size_t Alignment>
    class FixedMutexQueue {
    public:

        explicit FixedMutexQueue(size_t capacity = 1024) : _queue(capacity) {}

        bool try_push(const T& value) noexcept {
            std::lock_guard<std::mutex> lock(_mutex);
            return _queue.try_push(std::move(value));
        }

        bool try_pop(T& out) noexcept {
            std::lock_guard<std::mutex> lock(_mutex);
            return _queue.try_pop(out);
        }

        size_t pop_bulk(std::span<T> out) noexcept {
            std::lock_guard lock(_mutex);

            size_t count = 0;

            while (count < out.size() && !_queue.empty()) {
                _queue.try_pop(out[count++]);
            }

            return count;
        }

    private:
        mutable std::mutex _mutex;

        CircularQueue<T, Alignment> _queue;
    };


    template <typename T, size_t Alignment>
    class DynamicMutexQueue {
    public:

        explicit DynamicMutexQueue() = default;

        bool try_push(const T& value) {
            std::lock_guard<std::mutex> lock(_mutex);
            _queue.push(std::move(value));
            return true;
        }

        bool try_pop(T& out) {
            std::lock_guard<std::mutex> lock(_mutex);

            if (_queue.empty()) {
                return false;
            }

            out = std::move(_queue.front());
            _queue.pop();

            return true;
        }

        size_t pop_bulk(std::span<T> out) {
            std::lock_guard lock(_mutex);

            size_t count = 0;

            while (count < out.size() && !_queue.empty()) {
                out[count++] = std::move(_queue.front());
                _queue.pop();
            }

            return count;
        }

    private:
        mutable std::mutex _mutex;
        alignas(Alignment) std::queue<T> _queue;
    };
}
#endif //CONCAL_MUTEX_QUEUE_H
