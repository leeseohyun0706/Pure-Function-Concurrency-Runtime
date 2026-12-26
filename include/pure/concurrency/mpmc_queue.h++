
#ifndef CONCAL_MPMC_QUEUE_H
#define CONCAL_MPMC_QUEUE_H
#include <memory>
#include <atomic>
#include <cassert>
#include <span>
#include <utility>

namespace arcrill {
	template<
		typename T,
		size_t Alignment // Cache line align
	>
	class MPMCQueue
	// Implementation of Dmitry Vyukov's Bounded MPMC Queue
	// Reference : https://sites.google.com/site/1024cores/home/lock-free-algorithms/queues/bounded-mpmc-queue?pli=1&authuser=0
	{
	public:
		explicit MPMCQueue(size_t buffer_size)
			: _capacity(buffer_size), _buffer_mask(_capacity - 1)
			, _buffer(std::make_unique<Slot[]>(_capacity))
		{
			assert((_capacity >= 2) && ((_capacity & (_capacity - 1)) == 0));

			for (size_t i = 0; i != _capacity; i += 1)
				_buffer[i]._sequence.store(i, std::memory_order_relaxed);

		}

		~MPMCQueue() = default;

		bool try_push(const T& data) noexcept
		{
			auto pos = _tail.load(std::memory_order_relaxed);

			for (;;)
			{
				auto& cell = _buffer[pos & _buffer_mask];
				const auto seq = cell._sequence.load(std::memory_order_acquire);
				const auto diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos);

				if (diff < 0) return false;

				if (diff > 0) {
					pos = _tail.load(std::memory_order_relaxed);
					continue;
				}

				if (_tail.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
					cell._data = data;
					cell._sequence.store(pos + 1, std::memory_order_release);
					return true;
				}
			}

		}

		bool try_pop(T& data) noexcept
		{
			auto pos = _head.load(std::memory_order_relaxed);

			for (;;)
			{
				auto& cell = _buffer[pos & _buffer_mask];
				const auto seq = cell._sequence.load(std::memory_order_acquire);
				const auto diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos + 1);

				if (diff < 0) return false;

				if (diff > 0) {
					pos = _head.load(std::memory_order_relaxed);
					continue;
				}

				if (_head.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
					data = cell._data;
					cell._sequence.store(pos + _capacity, std::memory_order_release);
					return true;
				}
			}
		}


		size_t pop_bulk(std::span<T> output) noexcept {

			if (output.empty()) return 0;

			const auto limit = std::min(output.size(), _capacity);

			auto pos = _head.load(std::memory_order_relaxed);

			for (;;) {
				auto& first = _buffer[pos & _buffer_mask];

				const auto seq = first._sequence.load(std::memory_order_acquire);

				const auto diff = static_cast<intptr_t>(seq) - static_cast<intptr_t>(pos + 1);

				if (diff < 0) return 0;
				if (diff > 0) {
					pos = _head.load(std::memory_order_relaxed);
					continue;
				}


				size_t count = 1;
				for (; count < limit; ++count) {
					const auto index = pos + count;

					auto& cell = _buffer[index & _buffer_mask];

					if (cell._sequence.load(std::memory_order_acquire) != index + 1) break;
				}

				if (!_head.compare_exchange_weak(pos, pos+count, std::memory_order_relaxed, std::memory_order_relaxed)) continue;


				for (size_t i = 0; i < count; ++i) {
					const auto index = pos + i;

					auto& cell = _buffer[index & _buffer_mask];

					output[i] = std::as_const(cell._data);

					cell._sequence.store(index + _capacity, std::memory_order_release);
				}

				return count;
			}

		}
	private:
		struct alignas(Alignment) Slot
		{
			// _sequence should be updated after write/read for _data
			std::atomic<size_t>	_sequence; // 'turn' for turn-taking
			T _data;
		};

		const size_t _capacity;
		const size_t _buffer_mask;

		std::unique_ptr<Slot[]> _buffer;

		// Because both _head and _tail only indicate preempt slot, be able to use relaxed.
		alignas(Alignment) std::atomic<size_t>	_head{0};
		alignas(Alignment) std::atomic<size_t> _tail{0};

		MPMCQueue(MPMCQueue const&) = delete;
		void operator = (MPMCQueue const&) = delete;
	};
}
#endif //CONCAL_MPMC_QUEUE_H
