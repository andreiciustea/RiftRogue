#include <cstdio>

#include "TestHarness.h"

int main()
{
    auto& tests = test_harness::registry();
    std::printf("RiftRogue test suite: %zu tests\n\n", tests.size());

    int passed = 0;
    int failed = 0;

    for (const auto& t : tests)
    {
        std::printf("[ RUN      ] %s.%s\n", t.suite.c_str(), t.name.c_str());

        test_harness::currentFailureCount() = 0;
        t.body();

        if (test_harness::currentFailureCount() == 0)
        {
            std::printf("[       OK ] %s.%s\n", t.suite.c_str(), t.name.c_str());
            ++passed;
        }
        else
        {
            std::printf("[  FAILED  ] %s.%s\n", t.suite.c_str(), t.name.c_str());
            ++failed;
        }
    }

    std::printf("\n==============================\n");
    std::printf("PASSED: %d   FAILED: %d\n", passed, failed);
    std::printf("==============================\n");

    return failed == 0 ? 0 : 1;
}
