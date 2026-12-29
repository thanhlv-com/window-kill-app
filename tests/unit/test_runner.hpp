#pragma once

#include <functional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace test {

struct TestCase {
    std::string name;
    std::function<void()> run;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> run) {
        registry().push_back(TestCase{name, std::move(run)});
    }
};

inline void fail(const char* expression, const char* file, int line) {
    std::ostringstream stream;
    stream << file << ":" << line << ": assertion failed: " << expression;
    throw std::runtime_error(stream.str());
}

}  // namespace test

#define TEST_CASE(name)                                                   \
    static void test_fn_##name();                                         \
    static ::test::Registrar test_reg_##name(#name, &test_fn_##name);     \
    static void test_fn_##name()

#define EXPECT_TRUE(expression)                                           \
    do {                                                                  \
        if (!(expression)) {                                              \
            ::test::fail(#expression, __FILE__, __LINE__);                \
        }                                                                 \
    } while (false)

#define EXPECT_FALSE(expression) EXPECT_TRUE(!(expression))

#define EXPECT_EQ(actual, expected)                                       \
    do {                                                                  \
        if (!((actual) == (expected))) {                                  \
            ::test::fail(#actual " == " #expected, __FILE__, __LINE__);   \
        }                                                                 \
    } while (false)
