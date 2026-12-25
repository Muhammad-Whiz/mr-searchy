// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL base/logging.h shim — NOTREACHED() only (used by the theme engine
// after exhaustive switches). In Chromium this aborts; the shim does the
// same, with a message, so the failure is loud rather than silent.
#ifndef BASE_LOGGING_H_
#define BASE_LOGGING_H_

#include <cstdio>
#include <cstdlib>

namespace base {
namespace shim {

[[noreturn]] inline void NotReached(const char* file, int line) {
  std::fprintf(stderr, "NOTREACHED() hit at %s:%d\n", file, line);
  std::abort();
}

}  // namespace shim
}  // namespace base

#define NOTREACHED() ::base::shim::NotReached(__FILE__, __LINE__)

#endif  // BASE_LOGGING_H_
