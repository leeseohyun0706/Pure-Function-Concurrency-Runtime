
#ifndef CONCAL_SOURCE_H
#define CONCAL_SOURCE_H

#include <optional>
#include <string_view>
#include <concepts>

namespace envcfg {

    template<typename T>
    concept Source = requires(
        const T& source,
        std::string_view key
    )
    {
        {
            source.lookup(key)
        } -> std::same_as<std::optional<std::string>>;
    };

}

#endif //CONCAL_SOURCE_H
