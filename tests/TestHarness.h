#ifndef RIFTROGUE_TEST_HARNESS_H
#define RIFTROGUE_TEST_HARNESS_H

// Minimal test harness. Supports:
//
//   TEST(Suite, Name) { ... }
//   ASSERT_TRUE(cond)
//   ASSERT_FALSE(cond)
//   ASSERT_EQ(expected, actual)
//   ASSERT_NE(expected, actual)
//   ASSERT_FLOAT_NEAR(expected, actual, epsilon)
//
// Tests self-register at static-init time. tests/main.cpp iterates the
// registry and exits non-zero on any failure so CI can detect it.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

namespace test_harness
{
    struct TestCase
    {
        std::string suite;
        std::string name;
        std::function<void()> body;
    };

    inline std::vector<TestCase>& registry()
    {
        static std::vector<TestCase> tests;
        return tests;
    }

    struct TestRegistrar
    {
        TestRegistrar(const std::string& suite,
                      const std::string& name,
                      std::function<void()> body)
        {
            registry().push_back({suite, name, std::move(body)});
        }
    };

    inline int& currentFailureCount()
    {
        static int n = 0;
        return n;
    }

    inline void reportFailure(const char* file, int line, const std::string& msg)
    {
        std::fprintf(stderr, "  FAIL [%s:%d] %s\n", file, line, msg.c_str());
        ++currentFailureCount();
    }
}

#define TEST(Suite, Name)                                                 \
    static void Suite##_##Name##_fn();                                    \
    static ::test_harness::TestRegistrar Suite##_##Name##_reg(            \
        #Suite, #Name, Suite##_##Name##_fn);                              \
    static void Suite##_##Name##_fn()

#define ASSERT_TRUE(cond)                                                 \
    do {                                                                  \
        if (!(cond)) {                                                    \
            ::test_harness::reportFailure(__FILE__, __LINE__,             \
                "ASSERT_TRUE(" #cond ") failed");                         \
        }                                                                 \
    } while (0)

#define ASSERT_FALSE(cond)                                                \
    do {                                                                  \
        if (cond) {                                                       \
            ::test_harness::reportFailure(__FILE__, __LINE__,             \
                "ASSERT_FALSE(" #cond ") failed");                        \
        }                                                                 \
    } while (0)

#define ASSERT_EQ(expected, actual)                                       \
    do {                                                                  \
        auto _e = (expected);                                             \
        auto _a = (actual);                                               \
        if (!(_e == _a)) {                                                \
            ::test_harness::reportFailure(__FILE__, __LINE__,             \
                std::string("ASSERT_EQ(") + #expected + ", " + #actual +  \
                ") failed");                                              \
        }                                                                 \
    } while (0)

#define ASSERT_NE(expected, actual)                                       \
    do {                                                                  \
        auto _e = (expected);                                             \
        auto _a = (actual);                                               \
        if (_e == _a) {                                                   \
            ::test_harness::reportFailure(__FILE__, __LINE__,             \
                std::string("ASSERT_NE(") + #expected + ", " + #actual +  \
                ") failed");                                              \
        }                                                                 \
    } while (0)

#define ASSERT_FLOAT_NEAR(expected, actual, eps)                          \
    do {                                                                  \
        const float _e = static_cast<float>(expected);                    \
        const float _a = static_cast<float>(actual);                      \
        if (std::fabs(_e - _a) > (eps)) {                                 \
            ::test_harness::reportFailure(__FILE__, __LINE__,             \
                std::string("ASSERT_FLOAT_NEAR(") + #expected + ", " +    \
                #actual + ") failed (diff > eps)");                       \
        }                                                                 \
    } while (0)

#endif
