// A minimal test runner: TEST(name) registers a function, CHECK records a
// failure and keeps going, REQUIRE stops the current test.
#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace cwtest {

struct Case {
  const char* name;
  std::function<void()> fn;
};

std::vector<Case>& registry();
void fail(const char* file, int line, const std::string& what);

struct Stop {};

struct Reg {
  Reg(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

}  // namespace cwtest

#define CW_CAT2(a, b) a##b
#define CW_CAT(a, b) CW_CAT2(a, b)
#define TEST(name)                                                   \
  static void name();                                                \
  static cwtest::Reg CW_CAT(reg_, name)(#name, name);                \
  static void name()

#define CHECK(cond)                                                   \
  do {                                                                \
    if (!(cond)) cwtest::fail(__FILE__, __LINE__, #cond);             \
  } while (0)

#define REQUIRE(cond)                                                 \
  do {                                                                \
    if (!(cond)) {                                                    \
      cwtest::fail(__FILE__, __LINE__, #cond);                        \
      throw cwtest::Stop{};                                           \
    }                                                                 \
  } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) <= (eps))

#define CHECK_THROWS(expr, type)                                      \
  do {                                                                \
    bool thrown_ = false;                                             \
    try {                                                             \
      (void)(expr);                                                   \
    } catch (const type&) {                                           \
      thrown_ = true;                                                 \
    }                                                                 \
    if (!thrown_) cwtest::fail(__FILE__, __LINE__, #expr " did not throw " #type); \
  } while (0)
