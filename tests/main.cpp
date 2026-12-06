// ROCLIC
#include "tests/test_support.hpp"
#include <gtest/gtest.h>
// ROCLIC

namespace vimp::test {
NetworkRuntime &network() {
    // One initialization for the entire test process, matching the GNS lifecycle contract.
    static NetworkRuntime instance(make_logger("network-tests", "off"));
    return instance;
}
} // namespace vimp::test
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    try {
        (void)vimp::test::network();
        return RUN_ALL_TESTS();
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
// ROCLIC
