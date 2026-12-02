#pragma once

#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// TestFramework.h
//
// Minimal hand-rolled test registration/assertion framework. Deliberately
// not pulling in GoogleTest/Catch2 as a dependency for Core's own test
// suite: Core is the one module in the entire engine that must have zero
// external dependencies beyond the C++ standard library (everything else,
// including the third-party test framework choice for game-level tests,
// is free to depend on Core - but Core cannot depend on anything, or its
// "foundation everything else builds on" role is compromised the moment
// its own tests need a thirdparty submodule pulled in just to compile
// them). ~80 lines here versus a multi-thousand-line thirdparty test
// framework is the correct tradeoff for validating a foundation layer.
// ---------------------------------------------------------------------------

namespace lacrima::test
{
    struct TestCase
    {
        std::string name;
        std::function<void()> func;
    };

    class TestRegistry
    {
    public:
        static TestRegistry& Get()
        {
            static TestRegistry instance;
            return instance;
        }

        void Register(std::string name, std::function<void()> func)
        {
            m_cases.push_back({ std::move(name), std::move(func) });
        }

        int RunAll()
        {
            int passed = 0;
            int failed = 0;
            const char* filter = std::getenv("DT_TEST_FILTER");
            for (const TestCase& test : m_cases)
            {
                if (filter != nullptr && test.name.find(filter) == std::string::npos) continue;
                std::printf("[ RUN      ] %s\n", test.name.c_str());
                std::printf("Running test: %s...\n", test.name.c_str());
                std::fflush(stdout);
                s_currentTestFailed = false;
                try
                {
                    test.func();
                }
                catch (const std::exception& e)
                {
                    s_currentTestFailed = true;
                    std::printf("  Uncaught exception: %s\n", e.what());
                }

                if (s_currentTestFailed)
                {
                    std::printf("TEST FAILED: %s\n", test.name.c_str());
                    ++failed;
                }
                else
                {
                    std::printf("TEST PASSED: %s\n", test.name.c_str());
                    ++passed;
                }
            }

            std::printf("\n=== %d passed, %d failed (of %d total) ===\n", passed, failed, passed + failed);
            return failed == 0 ? 0 : 1;
        }

        static bool s_currentTestFailed;

    private:
        std::vector<TestCase> m_cases;
    };

    struct TestRegistrar
    {
        TestRegistrar(const std::string& name, std::function<void()> func)
        {
            TestRegistry::Get().Register(name, std::move(func));
        }
    };
}

#define DT_TEST(TestName)                                                                    \
    void DT_TEST_FUNC_##TestName();                                                           \
    static ::lacrima::test::TestRegistrar DT_TEST_REGISTRAR_##TestName(#TestName, DT_TEST_FUNC_##TestName); \
    void DT_TEST_FUNC_##TestName()

#define DT_EXPECT_TRUE(cond)                                                                   \
    do {                                                                                        \
        if (!(cond))                                                                            \
        {                                                                                       \
            std::printf("  EXPECT_TRUE failed at %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            ::lacrima::test::TestRegistry::s_currentTestFailed = true;                              \
        }                                                                                        \
    } while (0)

#define DT_EXPECT_EQ(a, b)                                                                                 \
    do {                                                                                                    \
        auto dt_val_a = (a);                                                                                \
        auto dt_val_b = (b);                                                                                \
        if (!(dt_val_a == dt_val_b))                                                                        \
        {                                                                                                    \
            std::printf("  EXPECT_EQ failed at %s:%d: %s != %s\n", __FILE__, __LINE__, #a, #b);              \
            ::lacrima::test::TestRegistry::s_currentTestFailed = true;                                           \
        }                                                                                                    \
    } while (0)

#define DT_EXPECT_NEAR(a, b, epsilon)                                                                       \
    do {                                                                                                      \
        auto dt_val_a = (a);                                                                                  \
        auto dt_val_b = (b);                                                                                   \
        if (std::abs(dt_val_a - dt_val_b) > (epsilon))                                                        \
        {                                                                                                       \
            std::printf("  EXPECT_NEAR failed at %s:%d: %s (%f) vs %s (%f)\n", __FILE__, __LINE__, #a, (double)dt_val_a, #b, (double)dt_val_b); \
            ::lacrima::test::TestRegistry::s_currentTestFailed = true;                                              \
        }                                                                                                        \
    } while (0)

#define DT_ASSERT(cond) DT_EXPECT_TRUE(cond)
#define DT_ASSERT_EQ(a, b) DT_EXPECT_EQ(a, b)

