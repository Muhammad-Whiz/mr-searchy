// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL base/strings/escape.h shim — EscapeUrlEncodedData only (used to
// build search-engine query URLs from omnibox input).
//
// Semantics decoded from the upstream charmap
// (base/strings/escape.cc, kUrlEscape — verified 2026-12-25 against
// chromium.googlesource.com main): ESCAPED are control chars, >127, and
// space (-> '+'), '"', '#', '$', '%', '&', '\'', '+', ';', '<', '=', '>',
// '?', '@', '[', '\\', ']', '^', '`', '{', '|', '}', DEL.
// SAFE (NOT escaped): '!','(',')',',','-','.','/',digits,':','A-Z','_','a-z','~'.
// HOST-VERIFICATION NOTE: re-check the charmap at the pinned revision
// during Phase B step 8; upstream may evolve it.
#ifndef BASE_STRINGS_ESCAPE_H_
#define BASE_STRINGS_ESCAPE_H_

#include <cstdio>
#include <string>

namespace base {

inline bool IsUrlUnreserved(char c) {
  // Mirrors the upstream kUrlEscape SAFE set exactly (see above).
  const bool alnum =
      (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9');
  return alnum || c == '!' || c == '(' || c == ')' || c == ',' ||
         c == '-' || c == '.' || c == '/' || c == ':' || c == '_' ||
         c == '~';
}

inline std::string EscapeUrlEncodedData(std::string_view text, bool use_plus) {
  std::string out;
  out.reserve(text.size());
  char buf[8];
  for (const char c : text) {
    if (use_plus && c == ' ') {
      out.push_back('+');
    } else if (IsUrlUnreserved(c)) {
      out.push_back(c);
    } else {
      std::snprintf(buf, sizeof(buf), "%%%02X",
                    static_cast<unsigned char>(c));
      out.append(buf);
    }
  }
  return out;
}

}  // namespace base

#endif  // BASE_STRINGS_ESCAPE_H_
