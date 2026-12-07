#pragma once

#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace testfw {

struct TestCase {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Registrar {
    Registrar(const std::string& name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

#define TEST_CASE(name) \
    static void test_fn_##name(); \
    static testfw::Registrar test_reg_##name(#name, test_fn_##name); \
    static void test_fn_##name()

#define REQUIRE(cond) \
    do { \
        if (!(cond)) { \
            std::ostringstream oss; \
            oss << __FILE__ << ":" << __LINE__ << " Assertion failed: " << #cond; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

#define REQUIRE_EQ(actual, expected) \
    do { \
        auto _a = (actual); \
        auto _e = (expected); \
        if (!(_a == _e)) { \
            std::ostringstream oss; \
            oss << __FILE__ << ":" << __LINE__ << " Expected " << #actual \
                << " == " << _e << ", got " << _a; \
            throw std::runtime_error(oss.str()); \
        } \
    } while (0)

} // namespace testfw
