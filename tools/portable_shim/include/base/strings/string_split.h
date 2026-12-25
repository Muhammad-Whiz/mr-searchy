// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL base/strings/string_split.h shim — SplitString for the exact
// call shapes used by the pure-logic modules.
#ifndef BASE_STRINGS_STRING_SPLIT_H_
#define BASE_STRINGS_STRING_SPLIT_H_

#include <string>
#include <vector>

#include "base/strings/string_util.h"

namespace base {

enum SplitResult {
  SPLIT_WANT_ALL,
  SPLIT_WANT_NONEMPTY,
};

inline std::vector<std::string> SplitString(StringPiece input,
                                            StringPiece separators,
                                            TrimPositions trim_positions,
                                            SplitResult split_result) {
  const std::string s = input.as_string();
  const std::string seps = separators.as_string();
  std::vector<std::string> out;
  size_t start = 0;
  const auto is_sep = [&seps](char c) {
    return seps.find(c) != std::string::npos;
  };
  const auto is_ws = [](char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' ||
           c == '\r';
  };
  const auto trim_one = [&](std::string piece) {
    size_t b = 0;
    size_t e = piece.size();
    if (trim_positions & TRIM_LEADING) {
      while (b < e && is_ws(piece[b])) {
        ++b;
      }
    }
    if (trim_positions & TRIM_TRAILING) {
      while (e > b && is_ws(piece[e - 1])) {
        --e;
      }
    }
    return piece.substr(b, e - b);
  };

  while (start <= s.size()) {
    size_t next = start;
    while (next < s.size() && !is_sep(s[next])) {
      ++next;
    }
    std::string piece = trim_one(s.substr(start, next - start));
    if (split_result == SPLIT_WANT_ALL || !piece.empty()) {
      out.push_back(std::move(piece));
    }
    if (next >= s.size()) {
      break;
    }
    start = next + 1;
  }
  return out;
}

}  // namespace base

#endif  // BASE_STRINGS_STRING_SPLIT_H_
