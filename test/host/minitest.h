// Tiny test harness for the host tests (no dependency to install).
#pragma once

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace minitest {

struct Case {
  const char *name;
  std::function<void()> fn;
};

inline std::vector<Case> &cases() {
  static std::vector<Case> c;
  return c;
}

inline int &failures() {
  static int f = 0;
  return f;
}

struct Register {
  Register(const char *name, std::function<void()> fn) { cases().push_back({name, std::move(fn)}); }
};

inline int run_all() {
  int failed_cases = 0;
  for (auto &c : cases()) {
    const int before = failures();
    c.fn();
    const bool ok = failures() == before;
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", c.name);
    if (!ok) ++failed_cases;
  }
  std::printf("\n%zu tests, %d failed\n", cases().size(), failed_cases);
  return failed_cases ? 1 : 0;
}

}  // namespace minitest

#define MT_CAT2(a, b) a##b
#define MT_CAT(a, b) MT_CAT2(a, b)
#define TEST(name)                                                              \
  static void name();                                                           \
  static minitest::Register MT_CAT(reg_, name)(#name, name);                    \
  static void name()

#define CHECK(cond)                                                             \
  do {                                                                          \
    if (!(cond)) {                                                              \
      std::printf("  %s:%d: CHECK(%s)\n", __FILE__, __LINE__, #cond);           \
      ++minitest::failures();                                                   \
    }                                                                           \
  } while (0)

#define CHECK_NEAR(a, b, tol)                                                   \
  do {                                                                          \
    const double _a = (a), _b = (b);                                            \
    if (!(std::fabs(_a - _b) <= (tol))) {                                       \
      std::printf("  %s:%d: %s = %.6g, expected %.6g +/- %g\n", __FILE__,       \
                  __LINE__, #a, _a, _b, (double)(tol));                         \
      ++minitest::failures();                                                   \
    }                                                                           \
  } while (0)
