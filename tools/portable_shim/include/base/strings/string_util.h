// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL base/strings/string_util.h shim — the exact subset the pure-logic
// modules use: case folding, prefix/suffix tests (both the CompareCase API
// and the legacy bool API), ASCII whitespace helpers, and TrimWhitespaceASCII.
#ifndef BASE_STRINGS_STRING_UTIL_H_
#define BASE_STRINGS_STRING_UTIL_H_

#include <algorithm>
#include <cctype>
#include <string>

#include "base/strings/string_piece.h"

namespace base {

enum class CompareCase { SENSITIVE, INSENSITIVE_ASCII };

// base/strings/string_split.h reuses the trim positions enum upstream too;
// defined here, included by string_split.h.
enum TrimPositions {
  TRIM_DEFAULT = 0,
  TRIM_LEADING = 1 << 0,
  TRIM_TRAILING = 1 << 1,
  TRIM_ALL = TRIM_LEADING | TRIM_TRAILING,
  TRIM_WHITESPACE = TRIM_ALL,
};

inline std::string ToLowerASCII(StringPiece s) {
  std::string out = s.as_string();
  std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return out;
}

inline std::string ToUpperASCII(StringPiece s) {
  std::string out = s.as_string();
  std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
    return static_cast<char>(std::toupper(c));
  });
  return out;
}

namespace internal {

inline bool StartsWithImpl(StringPiece s, StringPiece prefix, bool fold_case) {
  const std::string a = s.as_string();
  const std::string b = prefix.as_string();
  if (b.size() > a.size()) {
    return false;
  }
  if (!fold_case) {
    return a.compare(0, b.size(), b) == 0;
  }
  return ToLowerASCII(a.substr(0, b.size())) == ToLowerASCII(b);
}

inline bool EndsWithImpl(StringPiece s, StringPiece suffix, bool fold_case) {
  const std::string a = s.as_string();
  const std::string b = suffix.as_string();
  if (b.size() > a.size()) {
    return false;
  }
  if (!fold_case) {
    return a.compare(a.size() - b.size(), b.size(), b) == 0;
  }
  return ToLowerASCII(a.substr(a.size() - b.size())) == ToLowerASCII(b);
}

}  // namespace internal

// CompareCase API (modern Chromium).
inline bool StartsWith(StringPiece s, StringPiece prefix,
                       CompareCase case_sensitivity) {
  return internal::StartsWithImpl(
      s, prefix, case_sensitivity == CompareCase::INSENSITIVE_ASCII);
}
inline bool EndsWith(StringPiece s, StringPiece suffix,
                     CompareCase case_sensitivity) {
  return internal::EndsWithImpl(
      s, suffix, case_sensitivity == CompareCase::INSENSITIVE_ASCII);
}

// Legacy bool API (still used by a few Chromium call sites; the net
// accelerator uses it): `true` means case-insensitive.
inline bool StartsWith(StringPiece s, StringPiece prefix,
                       bool case_insensitive) {
  return internal::StartsWithImpl(s, prefix, case_insensitive);
}
inline bool EndsWith(StringPiece s, StringPiece suffix, bool case_insensitive) {
  return internal::EndsWithImpl(s, suffix, case_insensitive);
}

inline bool IsAsciiWhitespace(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' ||
         c == '\r';
}

inline bool ContainsWhitespace(StringPiece s) {
  for (const char c : s.view()) {
    if (IsAsciiWhitespace(c)) {
      return true;
    }
  }
  return false;
}

inline StringPiece TrimWhitespaceASCII(StringPiece input, TrimPositions pos) {
  const std::string_view v = input.view();
  size_t begin = 0;
  size_t end = v.size();
  const auto is_ws = [](char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\v' || c == '\f' ||
           c == '\r';
  };
  if (pos & TRIM_LEADING) {
    while (begin < end && is_ws(v[begin])) {
      ++begin;
    }
  }
  if (pos & TRIM_TRAILING) {
    while (end > begin && is_ws(v[end - 1])) {
      --end;
    }
  }
  return StringPiece(v.substr(begin, end - begin));
}

// Whitespace-only variant upstream also accepts; alias for the ASCII one is
// sufficient for the modules under test.
inline StringPiece TrimWhitespace(StringPiece input, TrimPositions pos) {
  return TrimWhitespaceASCII(input, pos);
}

}  // namespace base

#endif  // BASE_STRINGS_STRING_UTIL_H_
