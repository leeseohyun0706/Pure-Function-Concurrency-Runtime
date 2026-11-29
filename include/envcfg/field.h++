
#ifndef CONCAL_FIELD_H
#define CONCAL_FIELD_H

namespace envcfg {

    template<typename C, typename T>
    struct Field {
        T C::* member;
        const char* key;
    };

    template<typename C, typename T>
    constexpr auto field(T C::* member, const char* key) {
        return Field<C, T>{member, key};
    }
}

#endif //CONCAL_FIELD_H
