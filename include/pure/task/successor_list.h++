
#ifndef CONCAL_SUCCESSOR_LIST_H
#define CONCAL_SUCCESSOR_LIST_H
#include <atomic>

namespace arcrill {
    class Task;

    /**
     * @brief Represents a directed dependency edge between two tasks.
     *
     * @details
     * An edge is stored by the dependent task and linked into the predecessor's successor list.
     *
     * @par Ownership
     * Neither pointer member variable owns the reference object.
     *
     * @par Lifetime
     * The edge and its child task must remain valid while
     * the edge is linked or being visited.
     *
     * @see SuccessorList
     * @see Task::depends_on()
     */
    struct EdgeNode {
        Task* child = nullptr; ///< Dependent task
        EdgeNode* next = nullptr; ///< Next edge in the successor list.
    };

    /**
     * @brief Concurrent intrusive linked-list of task successors.
     *
     * @details
     * Supports concurrent successor registration and a closure operation.
     * Supposes that a task T has dependency with its given two other tasks, T has a successor list containing other two tasks.
     *
     * Once closed, the list rejects further registrations,
     * allowing callers to recognize dependencies whose predecessors have already completed.
     *
     * @par Ownership
     * Does not allocate, own, or destroy EdgeNode objects.
     *
     * @invariant A closed list never be reopened.
     * @invariant Each edge should be registered at most once.
     *
     * @see EdgeNode
     * @see Task::complete()
     */
    class SuccessorList {
    private:
        /// Sentinel representing a permanently closed list.
        static inline EdgeNode _closed{};

        /// Atomic list head.
        /// nullptr represents an empty open list.
        /// closed() represents a permanently closed list.
        /// Any other value points to the first registered edge.
        std::atomic<EdgeNode*> _head{nullptr};

        /// Returns the address of a permanently closed list.
        static EdgeNode* closed() noexcept { return &_closed; }

    public:
        SuccessorList() noexcept = default;
        SuccessorList(const SuccessorList&) noexcept = delete;
        SuccessorList& operator=(const SuccessorList&) noexcept = delete;

        bool try_attach(EdgeNode& node) noexcept {
            auto* head = _head.load(std::memory_order_acquire);

            while (head != closed()) {
                node.next = head;

                if (_head.compare_exchange_weak(head, &node, std::memory_order_acq_rel, std::memory_order_acquire)) return true;
            }

            return false;
        }

        /// An argument type Visitor&& should be noexcept.
        template<typename Visitor> requires std::is_invocable_v<Visitor&, Task&>
        bool close_and_visit(Visitor&& visit) noexcept {

            auto *node = _head.exchange(closed(), std::memory_order_acq_rel);

            if (node == closed()) return false;

            while (node != nullptr) {
                auto* next = node->next;
                auto* child = node->child;

                visit(*child);

                node = next;
            }
            return true;
        }
    };
}
#endif //CONCAL_SUCCESSOR_LIST_H
