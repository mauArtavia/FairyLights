#ifndef FAIRY_LIGHTS_TEST_SUPPORT_H
#define FAIRY_LIGHTS_TEST_SUPPORT_H

#include <cmath>
#include <cstring>
#include <exception>
#include <initializer_list>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

/*
 * Minimal test support for Fairy Lights, without external frameworks.
 *
 * Each test case is a function receiving its own TestContext, so cases
 * share no state. Failed checks report the file, line and condition, and
 * the executable exits with a non-zero code if any case fails.
 */
namespace test {

/**
 * @brief Collects the failed checks of a single test case.
 */
class TestContext {
  public:
    void fail(const char* file, int line, const std::string& message) {
      ++failures;
      std::cout << "    " << file << ":" << line << ": " << message << '\n';
    }

    int getFailures() const {
      return failures;
    }

  private:
    int failures = 0;
};

/**
 * @brief A named test case.
 */
struct TestCase {
    const char* name;
    void (*run)(TestContext&);
};

/**
 * @brief Formats a value for failure messages, with enough precision to
 * tell floats apart.
 */
template <typename T> std::string describe(const T& value) {
  std::ostringstream stream;
  stream << std::setprecision(9) << value;
  return stream.str();
}

/**
 * @brief Runs the given cases and returns the process exit code.
 *
 * With a case name as the only argument, only that case runs, which allows
 * running any case on its own.
 */
inline int runTests(const char* suite, std::initializer_list<TestCase> cases,
                    int argc, char** argv) {
  const char* only = argc > 1 ? argv[1] : nullptr;

  int run = 0;
  int failed = 0;

  for (const TestCase& testCase : cases) {
    if (only != nullptr && std::strcmp(only, testCase.name) != 0) { continue; }

    TestContext context;

    try {
      testCase.run(context);
    } catch (const std::exception& exception) {
      context.fail(__FILE__, __LINE__,
                   std::string("unexpected exception: ") + exception.what());
    } catch (...) { context.fail(__FILE__, __LINE__, "unexpected exception"); }

    ++run;

    const bool passed = context.getFailures() == 0;
    if (!passed) { ++failed; }

    std::cout << (passed ? "[PASS] " : "[FAIL] ") << suite << "."
              << testCase.name << '\n';
  }

  if (run == 0) {
    std::cout << suite << ": no test case matches \"" << (only ? only : "")
              << "\"\n";
    return 1;
  }

  std::cout << suite << ": " << run - failed << "/" << run << " passed\n";

  return failed == 0 ? 0 : 1;
}

} // namespace test

/**
 * @brief Checks a condition and reports it when false.
 */
#define FL_CHECK(context, condition)                                           \
  do {                                                                         \
    if (!(condition)) {                                                        \
      (context).fail(__FILE__, __LINE__, "CHECK(" #condition ") failed");      \
    }                                                                          \
  } while (0)

/**
 * @brief Checks that two values are equal and reports both when not.
 */
#define FL_CHECK_EQ(context, actual, expected)                                 \
  do {                                                                         \
    const auto flActual = (actual);                                            \
    const auto flExpected = (expected);                                        \
    if (!(flActual == flExpected)) {                                           \
      (context).fail(__FILE__, __LINE__,                                       \
                     "CHECK_EQ(" #actual ", " #expected "): " +                \
                         test::describe(flActual) +                            \
                         " != " + test::describe(flExpected));                 \
    }                                                                          \
  } while (0)

/**
 * @brief Checks that two numbers differ by at most a tolerance.
 */
#define FL_CHECK_NEAR(context, actual, expected, tolerance)                    \
  do {                                                                         \
    const double flActual = static_cast<double>(actual);                       \
    const double flExpected = static_cast<double>(expected);                   \
    if (!(std::fabs(flActual - flExpected) <= (tolerance))) {                  \
      (context).fail(__FILE__, __LINE__,                                       \
                     "CHECK_NEAR(" #actual ", " #expected "): " +              \
                         test::describe(flActual) + " vs " +                   \
                         test::describe(flExpected) + ", tolerance " +         \
                         test::describe(tolerance));                           \
    }                                                                          \
  } while (0)

#endif // FAIRY_LIGHTS_TEST_SUPPORT_H
