#pragma once

#include <exception>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace test {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) {
        registry().push_back(TestCase{name, std::move(fn)});
    }
};

inline void fail(const char* expr, const char* file, int line) {
    std::ostringstream oss;
    oss << file << ":" << line << ": assertion failed: " << expr;
    throw std::runtime_error(oss.str());
}

}  // namespace test

#define TEST_CASE(name)                                                   \
    static void test_fn_##name();                                         \
    static ::test::Registrar test_reg_##name(#name, &test_fn_##name);     \
    static void test_fn_##name()

#define EXPECT_TRUE(expr)                                                 \
    do {                                                                  \
        if (!(expr)) {                                                    \
            ::test::fail(#expr, __FILE__, __LINE__);                      \
        }                                                                 \
    } while (false)

#define EXPECT_FALSE(expr) EXPECT_TRUE(!(expr))

#define EXPECT_EQ(actual, expected)                                       \
    do {                                                                  \
        if (!((actual) == (expected))) {                                  \
            ::test::fail(#actual " == " #expected, __FILE__, __LINE__);   \
        }                                                                 \
    } while (false)
