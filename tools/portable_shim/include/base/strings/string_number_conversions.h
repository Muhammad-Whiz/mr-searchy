// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL base/strings/string_number_conversions.h shim — StringToInt only
// (the subset the net accelerator uses for IPv4 octet parsing).
#ifndef BASE_STRINGS_STRING_NUMBER_CONVERSIONS_H_
#define BASE_STRINGS_STRING_NUMBER_CONVERSIONS_H_

#include <string>

#include "base/strings/string_piece.h"

namespace base {

inline bool StringToInt(StringPiece input, int* out) {
  const std::string s = input.as_string();
  if (s.empty()) {
    return false;
  }
  try {
    size_t consumed = 0;
    int value = std::stoi(s, &consumed);
    if (consumed != s.size()) {
      return false;
    }
    if (out) {
      *out = value;
    }
    return true;
  } catch (...) {
    return false;
  }
}

}  // namespace base

#endif  // BASE_STRINGS_STRING_NUMBER_CONVERSIONS_H_
