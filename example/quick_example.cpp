#include <pure/runtime.h++>
#include <iostream>


// Note that only pure functions can be applied in the runtime.
double square(double x) { return x * x; }
double add(double a, double b) { return a + b; }


int main() {
    Runtime runtime;

    const auto pure_square = runtime.func_register(square);
    const auto pure_add = runtime.func_register(add);

    // Note that captured lambda is not pure function.
    const auto pure_square_lambda = runtime.func_register([](double x) {
        return x * x;
    });
    const auto pure_add_lambda = runtime.func_register([](double a, double b) {
        return a + b;
    });

    runtime.start();

    auto a = runtime.invoke(pure_square, 3.0); // 3 ^ 2
    auto b = runtime.invoke(pure_square, 4.0); // 4 ^ 2

    auto c = runtime.invoke(pure_square_lambda, a); // (3 ^ 2) ^ 2
    auto d = runtime.invoke(pure_add_lambda, a, b); // (3 ^ 2) + (4 ^ 2)

    auto e = runtime.invoke(pure_add, c, d); // ((3 ^ 2) ^ 2 ) + ((3 ^ 2) + (4 ^ 2))

    std::cout << "result = " << *e.wait_and_get() << std::endl; // result = 106
    std::cout << "expected = " << ((3 * 3) * (3 * 3)) + ((3 * 3) + (4 * 4)) << std::endl; // expected = 106


    runtime.shutdown();

    return 0;
}