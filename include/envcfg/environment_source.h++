
#ifndef CONCAL_ENVIRONMENT_SOURCE_H
#define CONCAL_ENVIRONMENT_SOURCE_H
#include <optional>
#include <string>
#include <cstdlib>

namespace envcfg {
    class EnvironmentSource {
    public:
        std::optional<std::string> lookup(std::string_view key) const {
            std::string name{key};

            const char* raw = std::getenv(name.c_str());

            if (!raw) return std::nullopt;
            return std::string{raw};
        }
    };
}
#endif //CONCAL_ENVIRONMENT_SOURCE_H
