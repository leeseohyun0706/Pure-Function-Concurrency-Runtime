
#ifndef CONCAL_TEST_CONFIG_H
#define CONCAL_TEST_CONFIG_H
#include <pure/core/configuration.h++>

namespace test {
    using namespace arcrill;

    inline RuntimeConfiguration make_config() {
        RuntimeConfiguration config;

        config.scheduler.worker_size = 4;
        config.scheduler.global_queue_batch_size = 8;


        config.tracing.enable = envcfg::get<bool>("FFF_TEST_TRACING_ENABLE", false);
        config.logging.enable = envcfg::get<bool>("FFF_TEST_LOGGING_ENABLE", false);
        config.logging.console = config.logging.enable;

        return config;
    }

    struct TestPolicyConfiguration : PolicyConfiguration {

        static constexpr bool logging_enable = false;
        static constexpr bool stats_enable = false;
        static constexpr bool tracing_enable = false;

    };
}

#endif //CONCAL_TEST_CONFIG_H
