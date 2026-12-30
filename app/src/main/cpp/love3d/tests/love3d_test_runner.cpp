// love3d host test runner.
#include "test_framework.h"

#include <cstdio>

int main()
{
    int total = 0;
    int passed = 0;
    int failedTests = 0;

    std::printf("love3d test runner — %zu test cases\n", love3dtest::registry().size());
    for (auto &tc : love3dtest::registry())
    {
        int before = love3dtest::failureCount();
        std::printf("[ RUN  ] %s\n", tc.name.c_str());
        try
        {
            tc.fn();
        }
        catch (const std::exception &e)
        {
            love3dtest::reportFailure(__FILE__, __LINE__, std::string("uncaught exception: ") + e.what());
        }
        catch (...)
        {
            love3dtest::reportFailure(__FILE__, __LINE__, "uncaught non-standard exception");
        }
        int after = love3dtest::failureCount();
        ++total;
        if (after == before)
        {
            std::printf("[  OK  ] %s\n", tc.name.c_str());
            ++passed;
        }
        else
        {
            std::printf("[ FAIL ] %s (%d checks failed)\n", tc.name.c_str(), after - before);
            ++failedTests;
        }
    }

    std::printf("\n%d/%d test cases passed, %d total check failures.\n",
                passed, total, love3dtest::failureCount());
    return (failedTests == 0) ? 0 : 1;
}
