
#ifndef CONCAL_VALIDATOR_H
#define CONCAL_VALIDATOR_H

namespace envcfg {

    template<typename T>
    struct Range {
        T min;
        T max;

        bool operator()(const T& value) {
            return value >= min && value <= max;
        }
    };

    template<typename T>
    struct Minimum {
        T min;

        bool operator()(const T& value) {
            return value >= min;
        }
    };
}
#endif //CONCAL_VALIDATOR_H
