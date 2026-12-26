
#ifndef CONCAL_ID_H
#define CONCAL_ID_H
#include <atomic>
#include <spdlog/fmt/fmt.h>

namespace arcrill {
    template<typename Tag>
    struct Id {
        uint64_t _value = 0;

        bool operator==(const Id& x) const = default;
    };

    struct FuncTag {};
    struct TaskTag {};
    struct WorkerTag{};
    struct RuntimeTag{};

    using FuncId = Id<FuncTag>;
    using TaskId = Id<TaskTag>;
    using WorkerId = Id<WorkerTag>;
    using RuntimeId = Id<RuntimeTag>;

    // IdGenerator creates indexes from 1 to max amount of uint64_t.
    template<typename ID>
    class IdGenerator {
    private:
        std::atomic<uint64_t> _counter{1};
    public:
        ID next() noexcept {
            return ID{
                _counter.fetch_add(1, std::memory_order_relaxed)
            };
        }
    };
}

template<typename Tag>
struct fmt::formatter<arcrill::Id<Tag>> : fmt::formatter<uint64_t> {
    auto format(const arcrill::Id<Tag>& id, fmt::format_context& ctx) const {
        return fmt::formatter<uint64_t>::format(id._value, ctx);
    }
};

#endif //CONCAL_ID_H
