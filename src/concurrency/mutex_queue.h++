
#ifndef CONCAL_MUTEX_QUEUE_H
#define CONCAL_MUTEX_QUEUE_H
#include <mutex>
#include <condition_variable>
#include <queue>
#include <vector>
#include <cassert>

template<typename T, size_t Alignment>
class CircularQueue {
private:
    alignas(Alignment) std::vector<T> _buffer;

    size_t _capacity;
    size_t _front;
    size_t _rear;
    size_t _size;
    size_t _mask;

public:

    explicit CircularQueue(size_t capacity = 1024) : _buffer(capacity), _capacity(capacity), _front(0), _rear(-1), _size(0), _mask(capacity - 1) {
        assert((_capacity >= 2) && ((_capacity & (_capacity - 1)) == 0));
    }

    [[nodiscard]] bool empty() const {
        return _size == 0;
    }
    [[nodiscard]] size_t size() const { return _size; }
    [[nodiscard]] size_t capacity() const { return _capacity; }
    [[nodiscard]] bool full() const { return _size >= _capacity; }


    void pop() {
        if (empty()) {
            throw std::underflow_error("Queue is empty");
        }
        _front = (_front + 1) & _mask;
        _size--;
    }
    void push(const T& data) {
        if (full()) {
            throw std::overflow_error("Queue is full");
        }
        _rear = (_rear + 1) & _mask;
        _buffer[_rear] = data;
        _size++;
    }

    T peek() const {
        if (empty()) {
            throw std::underflow_error("Queue is empty");
        }
        return _buffer[_front];
    }
};


template <typename T, size_t Alignment>
class MutexQueue {
public:
    explicit MutexQueue(size_t capacity = 1024) : _queue(capacity) {}
    bool try_push(const T& value) {
        {
            std::lock_guard<std::mutex> lock(_mutex);
            if (_stopped) {
                return false;
            }
            _queue.push(std::move(value));
        }
        _cv.notify_one();
        return true;
    }

    bool try_pop(T& out) {
        std::lock_guard<std::mutex> lock(_mutex);

        if (_queue.empty()) {
            return false;
        }

        out = std::move(_queue.peek());
        _queue.pop();
        return true;
    }


    void stop() {
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _stopped = true;
        }
        _cv.notify_all();
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(_mutex);
        return _queue.empty();
    }

    size_t pop_bulk(std::span<T> out) {
        std::lock_guard lock(_mutex);

        size_t count = 0;

        while (count < out.size() && !_queue.empty()) {
            out[count++] = std::move(_queue.peek());
            _queue.pop();
        }

        return count;
    }

private:
    mutable std::mutex _mutex;
    std::condition_variable _cv;
    alignas(Alignment) CircularQueue<T, Alignment> _queue;
    bool _stopped = false;
};

#endif //CONCAL_MUTEX_QUEUE_H
