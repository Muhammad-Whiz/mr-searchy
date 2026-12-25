// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Test-runner main for the portable shim: executes every TEST registered by
// the compiled test translation units, prints per-case results, and exits
// non-zero if any expectation failed. Mirrors gtest's console shape loosely
// so CI logs stay readable.

#include <cstdio>
#include <string>

#include "testing/gtest/include/gtest/gtest.h"

int main() {
  auto& tests = ::blackbox_shim::Registry();
  int total_failures = 0;
  int failed_cases = 0;
  std::printf("[==========] Running %zu pure-logic test cases.\n",
              tests.size());
  for (const ::blackbox_shim::ShimTest& test : tests) {
    std::string name = std::string(test.suite) + "." + test.name;
    std::printf("[ RUN      ] %s\n", name.c_str());
    ::blackbox_shim::CurrentFailures() = 0;
    test.body();
    const int failures = ::blackbox_shim::CurrentFailures();
    total_failures += failures;
    if (failures == 0) {
      std::printf("[       OK ] %s\n", name.c_str());
    } else {
      ++failed_cases;
      std::printf("[  FAILED  ] %s (%d expectation failure%s)\n",
                  name.c_str(), failures, failures == 1 ? "" : "s");
    }
  }
  std::printf("[==========] %zu test cases: %d passed, %d failed.\n",
              tests.size(), static_cast<int>(tests.size()) - failed_cases,
              failed_cases);
  if (total_failures != 0) {
    std::printf("pure-logic tests: FAILED (%d expectation failures)\n",
                total_failures);
    return 1;
  }
  std::printf("pure-logic tests: all passed\n");
  return 0;
}
