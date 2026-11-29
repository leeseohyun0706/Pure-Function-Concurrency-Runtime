
#ifndef CONCAL_FUNC_H
#define CONCAL_FUNC_H
#include <variant>
#include <functional>
#include <memory>


#include <pure/id.h++>


template<typename Signature>
class PureFunc;


// Warning : DO NOT USE a Capture Lambda (that is actually not pure function since a Lambda captures outside variables or states).
template<typename R, typename... Args>
class PureFunc<R(Args...)> {
private:
    FuncId _id;
    R (*_callable)(Args...);
public:

    PureFunc(const FuncId& id, R(*fn)(Args...)) : _id(id), _callable(fn) {}

    auto invoke(Args... args) const {
        // return operator()(std::forward<Args>(args)...);
        return _callable(std::forward<Args>(args)...);
    }
};





// Type Deduction Specialization
// WHY THEY DON'T GENERALIZE FUNCTION TEMPLATE SIGNATURE???
template <typename R, typename... Args>
PureFunc(FuncId, R(*)(Args...)) -> PureFunc<R(Args...)>;

template <typename F, typename Op = decltype(&F::operator())>
struct deduce_signature;

// For Lambda, but IDK how R(ClassType::*)(Args...) works.
template <typename F, typename R, typename ClassType, typename... Args>
struct deduce_signature<F, R(ClassType::*)(Args...) const> {
    using type = R(Args...);
};

// When Lambda is received, its template type is deduced to R(Args...) which is a function type removed Lambda Class.
// <lambda R(Args...)> -> deduce_signature<lambda R(Args...)>
// deduce_signature<lambda R(Args...)>::type -> R(Args...)
template <typename F>
PureFunc(FuncId, F) -> PureFunc<typename deduce_signature<F>::type>;


#endif //CONCAL_FUNC_H
