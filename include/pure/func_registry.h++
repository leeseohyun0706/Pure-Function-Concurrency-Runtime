
#ifndef CONCAL_FUNC_REGISTRY_H
#define CONCAL_FUNC_REGISTRY_H
#include <pure/task/func.h++>

#include <memory>
#include <vector>

namespace arcrill {
    class FuncRegistry {
    private:

        using Deleter = void(*)(const void*) noexcept;
        using CallableOwnerPtr = std::unique_ptr<const void, Deleter>;

        std::vector<CallableOwnerPtr> _entries;

        template<typename F>
        static void destroy(const void* context) noexcept {
            delete static_cast<const F*>(context);
        }

    public:

        template<typename Signature, typename F>
        PureFunc<Signature> add(FuncId id, F&& fn) {
            using T = std::decay_t<F>;

            CallableOwnerPtr owner{
                new const T(std::forward<F>(fn)),
                &destroy<T>
            };

            PureFunc<Signature> func{
                id, owner.get(), &PureFunc<Signature>::template invoke_impl<T>
            };

            _entries.emplace_back(std::move(owner));

            return func;
        }
    };
}
#endif //CONCAL_FUNC_REGISTRY_H
