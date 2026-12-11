
#ifndef ENV_CFG_H
#define ENV_CFG_H
#include <concepts>
#include <string_view>

#include <charconv>

#include "source.h++"
#include "environment_source.h++"
#include "validator.h++"
#include "field.h++"

#include <algorithm>
#include <ranges>


namespace envcfg {
    template<typename T>
    struct Parser;

    template<typename T>
        requires ((std::integral<T> && !std::same_as<T, bool>) || std::floating_point<T>)
    struct Parser<T> {
        static T parse(std::string_view str) {
            T value{};

            auto [ptr, ec] = std::from_chars(
                str.data(),
                str.data() + str.size(),
                value
                );

            if (ec != std::errc{} || ptr != str.data() + str.size()) { throw std::invalid_argument("Invalid Number"); }

            return value;
        }
    };

    // boolean
    template<>
    struct Parser<bool> {
        static bool parse(std::string_view str1) {

            std::string str = std::string{str1};
            std::ranges::transform(str1, str.begin(), [](unsigned char c) { return std::tolower(c); });

            if (str == "true" || str == "1" || str == "on") return true;
            if (str == "false" || str == "0" || str == "off") return false;

            throw std::invalid_argument("Invalid Boolean");
        }
    };

    template<>
    struct Parser<std::string> {
        static std::string parse(std::string_view str) {
            return std::string{str};
        }
    };

    template<typename T, Source S = EnvironmentSource>
    T get(const char* name, T fallback, const S& source = {}) {
        auto raw = source.lookup(name);

        if (!raw) { return fallback; }

        try {
            return Parser<T>::parse(*raw);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument(std::string{name} + ": " + error.what());
        }
    }


    template<typename T, typename V, Source S = EnvironmentSource>
    T get_checked(const char* name, T fallback, V validator, const S& source = {}) {
        auto value = get<T>(name, fallback, source);

        if (!validator(value))
            throw std::invalid_argument(std::string{name} + ": Validation failed");
        return value;
    }

    template<typename T>
    struct Binding;

    template<typename C, typename T>
    void load_field(C& config, const Field<C, T>& field) {
        auto& value = config.*(field.member);

        value = envcfg::get<T>(
            field.key,
            value
            );
    }


    template<typename T>
    void load_into(T& config) {
        std::apply(
            [&config](const auto&... fields) {
                (load_field(config, fields), ...);
            },
            Binding<T>::fields
        );
    }

    template<typename T>
    T load() {
        T config{};

        load_into(config);

        return config;
    }
}

#endif //ENV_CFG_H
