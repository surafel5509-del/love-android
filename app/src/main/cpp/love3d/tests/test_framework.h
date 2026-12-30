// Minimal dependency-free test framework for love3d host tests.
#pragma once

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace love3dtest
{
struct TestCase
{
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase> &registry()
{
    static std::vector<TestCase> r;
    return r;
}

inline int &failureCount()
{
    static int f = 0;
    return f;
}

struct Registrar
{
    Registrar(const std::string &name, std::function<void()> fn)
    {
        registry().push_back({name, fn});
    }
};

inline void reportFailure(const char *file, int line, const std::string &msg)
{
    ++failureCount();
    std::fprintf(stderr, "  FAIL %s:%d: %s\n", file, line, msg.c_str());
}

} // namespace love3dtest

#define TEST(name)                                                              \
    static void name();                                                         \
    static ::love3dtest::Registrar reg_##name(#name, name);                     \
    static void name()

#define CHECK(cond)                                                             \
    do { if (!(cond)) ::love3dtest::reportFailure(__FILE__, __LINE__, "CHECK(" #cond ")"); } while (0)

#define CHECK_NEAR(a, b, eps)                                                  \
    do {                                                                       \
        double _d = (double)(a) - (double)(b);                                  \
        if (std::fabs(_d) > (eps))                                             \
            ::love3dtest::reportFailure(__FILE__, __LINE__,                     \
                "CHECK_NEAR(" #a ", " #b ") got " + std::to_string((double)(a)) + \
                " vs " + std::to_string((double)(b)));                         \
    } while (0)

#define CHECK_EQ(a, b) CHECK((a) == (b))
