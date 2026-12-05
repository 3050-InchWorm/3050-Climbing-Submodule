/*
 * test_framework.h - a minimal unit test framework (no external dependencies)
 *
 *   TEST(name) { CHECK(...); CHECK_EQ(a, b); }
 *   TEST_MAIN("suite name", setUp)   // setUp runs before every test
 *
 * CHECK / CHECK_EQ / CHECK_CONTAINS record a failure and keep going.
 * REQUIRE stops the current test (use it before indexing into a vector, etc).
 */

#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <cstdio>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace testing {

struct TestAbort {
    std::string msg;
};

struct TestCase {
    const char *name;
    void (*fn)();
};

inline std::vector<TestCase> &registry() {
    static std::vector<TestCase> r;
    return r;
}

struct Registrar {
    Registrar(const char *name, void (*fn)()) { registry().push_back({name, fn}); }
};

inline int &failureCount() {
    static int n = 0;
    return n;
}

template <typename T>
std::string show(const T &v) {
    std::ostringstream os;
    if constexpr (std::is_same_v<T, bool>) {
        os << (v ? "true" : "false");
    } else if constexpr (std::is_integral_v<T> || std::is_enum_v<T>) {
        os << static_cast<long long>(v);   // print uint8_t as a number, not a char
    } else {
        os << v;
    }
    return os.str();
}

inline void fail(const char *file, int line, const std::string &what) {
    std::printf("    FAIL %s:%d: %s\n", file, line, what.c_str());
    failureCount()++;
}

inline int runAll(const char *suite, void (*setUp)()) {
    int failedTests = 0;
    std::printf("[%s]\n", suite);
    for (const TestCase &t : registry()) {
        int before = failureCount();
        try {
            if (setUp) setUp();
            t.fn();
        } catch (const TestAbort &a) {
            fail("REQUIRE", 0, a.msg);
        }
        bool ok = (failureCount() == before);
        if (!ok) failedTests++;
        std::printf("  %s  %s\n", ok ? "PASS" : "FAIL", t.name);
    }
    std::printf("  -> %zu tests, %d failed\n\n", registry().size(), failedTests);
    return failedTests == 0 ? 0 : 1;
}

}  // namespace testing

#define TEST(name)                                              \
    static void name();                                         \
    static testing::Registrar name##_registrar(#name, name);    \
    static void name()

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) testing::fail(__FILE__, __LINE__, "CHECK(" #cond ")"); \
    } while (0)

#define CHECK_EQ(actual, expected)                                          \
    do {                                                                    \
        auto _a = (actual);                                                 \
        auto _e = (expected);                                               \
        if (!(_a == _e))                                                    \
            testing::fail(__FILE__, __LINE__,                               \
                          "CHECK_EQ(" #actual ", " #expected "): got " +    \
                              testing::show(_a) + ", expected " +           \
                              testing::show(_e));                           \
    } while (0)

#define CHECK_CONTAINS(haystack, needle)                                    \
    do {                                                                    \
        std::string _h = (haystack);                                        \
        std::string _n = (needle);                                          \
        if (_h.find(_n) == std::string::npos)                               \
            testing::fail(__FILE__, __LINE__,                               \
                          "expected \"" + _n + "\" in \"" + _h + "\"");     \
    } while (0)

#define REQUIRE(cond)                                                       \
    do {                                                                    \
        if (!(cond))                                                        \
            throw testing::TestAbort{std::string(__FILE__) + ":" +          \
                                     std::to_string(__LINE__) +             \
                                     ": REQUIRE(" #cond ")"};               \
    } while (0)

#define TEST_MAIN(suite, setUp) \
    int main() { return testing::runAll(suite, setUp); }

#endif  // TEST_FRAMEWORK_H
