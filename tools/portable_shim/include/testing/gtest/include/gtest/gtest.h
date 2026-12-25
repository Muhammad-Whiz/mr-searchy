// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL gtest-compatible shim — host-independent execution of the pure
// logic unit tests.
//
// WHY THIS EXISTS
//   The product's decision logic (omnibox resolution, net-accelerator
//   scoring, tab-sleep policy, theme/motion tokens) is deliberately pure
//   C++ with no Chromium dependencies. Its unit tests, however, use the
//   gtest API and run inside //base-linked targets on the build host. This
//   shim implements exactly the gtest subset those tests use, so the same
//   test source files compile and RUN in any environment with a C++20
//   compiler — CI verifies the logic today, not "someday on the host".
//
// WHAT THIS IS NOT
//   This is not gtest. Macros share names and semantics for the used subset
//   only (EXPECT/ASSERT comparisons and booleans, including the
//   `EXPECT_X(a, b) << "message"` streaming syntax, implemented with gtest's
//   own switch/if/else-return structure). The authoritative test run remains
//   `blackbox_unittests` (real gtest, real //base, real GURL) on the
//   approved build host; this shim is a fast, honest first line of defense
//   for pure logic.
#ifndef TESTING_GTEST_INCLUDE_GTEST_GTEST_H_
#define TESTING_GTEST_INCLUDE_GTEST_GTEST_H_

#include <cstdio>
#include <sstream>
#include <type_traits>
#include <string>
#include <vector>

namespace blackbox_shim {

// ---------------------------------------------------------------- registry

struct ShimTest {
  const char* suite;
  const char* name;
  void (*body)();
};

inline std::vector<ShimTest>& Registry() {
  static std::vector<ShimTest> registry;
  return registry;
}

inline int& CurrentFailures() {
  static thread_local int failures = 0;
  return failures;
}

// ------------------------------------------------------- streamed messages

// The `<<`-chained message object: ASSERT/EXPECT macros end with
// `... = StreamMsg()` so a user-suffix `<< "msg"` binds here first, then the
// recorder's operator= fires with the full text (gtest's exact structure).
class StreamMsg {
 public:
  template <typename T>
  StreamMsg& operator<<(const T& value) {
    os_ << value;
    return *this;
  }
  std::string str() const { return os_.str(); }

 private:
  std::ostringstream os_;
};

// Value printer: streams when possible, otherwise a placeholder.
template <typename T>
auto PrintValue(const T& value, std::ostream& os, int)
    -> decltype(os << value, void()) {
  os << value;
}
template <typename T>
void PrintValue(const T&, std::ostream&, long) {}

template <typename T>
std::string FormatValue(const T& value) {
  if constexpr (std::is_enum_v<T>) {
    // Enums (decisions, themes, tokens) print as their underlying value;
    // diagnostic only.
    return std::to_string(static_cast<long long>(value));
  }
  std::ostringstream os;
  PrintValue(value, os, 0);
  return os.str();
}

// ------------------------------------------------------------- recorders

inline void RecordFailure(const char* file, int line,
                          const std::string& message) {
  ++CurrentFailures();
  std::printf("      %s:%d: Failure\n      %s\n", file, line,
              message.c_str());
}

// EXPECT_*: records a non-fatal failure; the streamed suffix is appended.
class ExpectRecorder {
 public:
  ExpectRecorder(const char* file, int line, const char* kind,
                 const char* expr)
      : file_(file), line_(line), kind_(kind), expr_(expr) {}

  template <typename A, typename B>
  ExpectRecorder& operator()(const A& a, const B& b) {
    detail_ = std::string("\n  lhs = ") + FormatValue(a) + "\n  rhs = " +
              FormatValue(b);
    return *this;
  }

  // Capture-only form (booleans / single expressions).
  ExpectRecorder& operator()() { return *this; }

  void operator=(const StreamMsg& suffix) {
    RecordFailure(file_, line_,
                  std::string(kind_) + " failed: " + expr_ + detail_ +
                      (suffix.str().empty() ? "" : "\n  " + suffix.str()));
  }

 private:
  const char* file_;
  int line_;
  const char* kind_;
  const char* expr_;
  std::string detail_;
};

// ASSERT_*: records and RETURNS from the test body (fatal failure), still
// accepting the streamed suffix (see StreamMsg above).
class FatalRecorder {
 public:
  FatalRecorder(const char* file, int line, const char* kind,
                const char* expr)
      : file_(file), line_(line), kind_(kind), expr_(expr) {}

  template <typename A, typename B>
  FatalRecorder& operator()(const A& a, const B& b) {
    detail_ = std::string("\n  lhs = ") + FormatValue(a) + "\n  rhs = " +
              FormatValue(b);
    return *this;
  }
  FatalRecorder& operator()() { return *this; }

  // gtest's AssertHelper::operator= returns void; `return recorder = msg`
  // is therefore legal in a void test body.
  void operator=(const StreamMsg& suffix) {
    RecordFailure(file_, line_,
                  std::string(kind_) + " failed: " + expr_ + detail_ +
                      (suffix.str().empty() ? "" : "\n  " + suffix.str()));
  }

 private:
  const char* file_;
  int line_;
  const char* kind_;
  const char* expr_;
  std::string detail_;
};

}  // namespace blackbox_shim

// ----------------------------------------------------------- macro machinery

// gtest's ambiguous-else blocker: the trailing `switch(0) case 0: default:`
// makes any user `else` attach to the macro's inner if, not leak out.
#define BLACKBOX_SHIM_STATEMENT_ switch (0) case 0: default:

#define EXPECT_EQ(a, b)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if ((a) == (b)) ;                                                         \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_EQ",           \
                                 #a " == " #b)(a, b) = ::blackbox_shim::StreamMsg()

#define EXPECT_NE(a, b)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if ((a) != (b)) ;                                                         \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_NE",           \
                                 #a " != " #b)(a, b) = ::blackbox_shim::StreamMsg()

#define EXPECT_TRUE(x)                                                      \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if (static_cast<bool>(x)) ;                                               \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_TRUE",         \
                                 #x)() = ::blackbox_shim::StreamMsg()

#define EXPECT_FALSE(x)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if (!static_cast<bool>(x)) ;                                              \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_FALSE",        \
                                 #x)() = ::blackbox_shim::StreamMsg()

#define EXPECT_GE(a, b)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if ((a) >= (b)) ;                                                         \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_GE",           \
                                 #a " >= " #b)(a, b) = ::blackbox_shim::StreamMsg()

#define EXPECT_GT(a, b)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if ((a) > (b)) ;                                                          \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_GT",           \
                                 #a " > " #b)(a, b) = ::blackbox_shim::StreamMsg()

#define EXPECT_NEAR(a, b, eps)                                              \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if (((a) > (b) ? (a) - (b) : (b) - (a)) <= (eps)) ;                        \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_NEAR",          \
                                 #a " ~= " #b)(a, b) = ::blackbox_shim::StreamMsg()

#define EXPECT_DOUBLE_EQ(a, b) EXPECT_NEAR(a, b, 1e-9)

#define EXPECT_LE(a, b)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if ((a) <= (b)) ;                                                         \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_LE",           \
                                 #a " <= " #b)(a, b) = ::blackbox_shim::StreamMsg()

#define EXPECT_LT(a, b)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if ((a) < (b)) ;                                                          \
  else ::blackbox_shim::ExpectRecorder(__FILE__, __LINE__, "EXPECT_LT",           \
                                 #a " < " #b)(a, b) = ::blackbox_shim::StreamMsg()

// ASSERT_*: on failure, returns from the test body. Expansion mirrors
// gtest: `if (ok) ; else if (AlwaysTrue()) ; else return recorder = msg`,
// so the user suffix `<< "message"` binds inside the return expression.
#define ASSERT_EQ(a, b)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if ((a) == (b)) ;                                                         \
  else return ::blackbox_shim::FatalRecorder(__FILE__, __LINE__, "ASSERT_EQ",     \
                                       #a " == " #b)(a, b) =                \
           ::blackbox_shim::StreamMsg()

#define ASSERT_TRUE(x)                                                      \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if (static_cast<bool>(x)) ;                                               \
  else return ::blackbox_shim::FatalRecorder(__FILE__, __LINE__, "ASSERT_TRUE",   \
                                       #x)() = ::blackbox_shim::StreamMsg()

#define ASSERT_FALSE(x)                                                     \
  BLACKBOX_SHIM_STATEMENT_                                                        \
  if (!static_cast<bool>(x)) ;                                              \
  else return ::blackbox_shim::FatalRecorder(__FILE__, __LINE__, "ASSERT_FALSE",  \
                                       #x)() = ::blackbox_shim::StreamMsg()

// ------------------------------------------------------------- registration

#define BLACKBOX_SHIM_CAT_INNER_(a, b) a##b
#define BLACKBOX_SHIM_CAT_(a, b) BLACKBOX_SHIM_CAT_INNER_(a, b)

#define TEST(suite_name, test_name)                                        \
  static void BLACKBOX_SHIM_CAT_(blackbox_shim_body_, __LINE__)();                     \
  static const int BLACKBOX_SHIM_CAT_(blackbox_shim_reg_, __LINE__) =                  \
      (::blackbox_shim::Registry().push_back(                                    \
           ::blackbox_shim::ShimTest{#suite_name, #test_name,                    \
                               &BLACKBOX_SHIM_CAT_(blackbox_shim_body_, __LINE__)}),   \
       0);                                                                 \
  static void BLACKBOX_SHIM_CAT_(blackbox_shim_body_, __LINE__)()

#endif  // TESTING_GTEST_INCLUDE_GTEST_GTEST_H_
