
#ifndef CONCAL_FUNC_H
#define CONCAL_FUNC_H
#include <variant>
#include <functional>
#include <memory>


#include <pure/id.h++>


#define FFF_PURE_FUNC_CUSTOM_TYPE_ERASURE


template<typename Signature>
class PureFunc;


template<typename R, typename... Args>
class PureFunc<R(Args...)> {
private:
    FuncId _id;

    using Callable = R(*)(const void*, Args...);
    const void* _context;
    Callable _callable;



public:

    // PureFunc(const FuncId& id, R(*fn)(Args...)) : _id(id), _callable(fn) {}
    PureFunc(FuncId id, const void* context, Callable callable) : _id(id), _context(context), _callable(callable) {}

    auto invoke(Args... args) const {
        return _callable(_context, std::forward<Args>(args)...);
    }

    template<typename F>
    static R invoke_impl(const void* context, Args... args) {
        const auto& fn = *static_cast<const F*>(context);

        if constexpr (std::is_void_v<R>) {
            std::invoke(fn, std::forward<Args>(args)...);
            return;
        } else {
            return std::invoke(fn, std::forward<Args>(args)...);
        }
    }

#ifndef FFF_PURE_FUNC_CUSTOM_TYPE_ERASURE
    auto invoke(Args... args) const {
        return _callable(std::forward<Args>(args)...);
    }
#endif
};





// Type Deduction Specialization
template <typename R, typename... Args>
PureFunc(FuncId, R(*)(Args...)) -> PureFunc<R(Args...)>;

template<typename F>
struct deduce_signature
    : deduce_signature<decltype(&F::operator())> {};


// Function pointer
template<typename R, typename... Args>
struct deduce_signature<R(*)(Args...)> {
    using type = R(Args...);
};


// Const member function pointer
template<typename R, typename C, typename... Args>
struct deduce_signature<R(C::*)(Args...) const> {
    using type = R(Args...);
};


// Non-const member function pointer
template<typename R, typename C, typename... Args>
struct deduce_signature<R(C::*)(Args...)> {
    using type = R(Args...);
};

// When Lambda is received, its template type is deduced to R(Args...) which is a function type removed Lambda Class.
// <lambda R(Args...)> -> deduce_signature<lambda R(Args...)>
// deduce_signature<lambda R(Args...)>::type -> R(Args...)
template <typename F>
PureFunc(FuncId, F) -> PureFunc<typename deduce_signature<F>::type>;


#endif //CONCAL_FUNC_H
