
#ifndef CONCAL_ALLOCATOR_H
#define CONCAL_ALLOCATOR_H
#include <memory_resource>
#include <utility>

namespace arcrill {
    class PmrSynchronizedPoolAllocator {
    public:
        template<typename T, typename... Args>
        T* create(Args&&... args) {
            return _allocator.new_object<T>(
                std::forward<Args>(args)...
            );
        }

        template<typename T>
        void destroy(T* ptr) noexcept {
            _allocator.delete_object(ptr);
        }

    private:
        std::pmr::synchronized_pool_resource _pool;
        std::pmr::polymorphic_allocator<> _allocator{&_pool};
    };

    class DefaultAllocator {
    public:
        template<typename T, typename... Args>
        T* create(Args&&... args) {
            return new T(
                std::forward<Args>(args)...
            );
        }

        template<typename T>
        static void destroy(T* ptr) noexcept {
            delete ptr;
        }
    };
}
#endif //CONCAL_ALLOCATOR_H
