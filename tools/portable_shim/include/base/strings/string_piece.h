// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL base::StringPiece shim (subset used by the pure-logic modules):
// construction from const char* / std::string / string_view, as_string().
#ifndef BASE_STRINGS_STRING_PIECE_H_
#define BASE_STRINGS_STRING_PIECE_H_

#include <string>
#include <string_view>

namespace base {

class StringPiece {
 public:
  StringPiece() = default;
  StringPiece(const char* s) : view_(s ? s : "") {}
  StringPiece(const char* s, size_t len) : view_(s, len) {}
  StringPiece(const std::string& s) : view_(s) {}
  StringPiece(std::string_view v) : view_(v) {}

  std::string as_string() const { return std::string(view_); }
  operator std::string() const { return std::string(view_); }
  size_t size() const { return view_.size(); }
  size_t length() const { return view_.size(); }
  bool empty() const { return view_.empty(); }
  const char* data() const { return view_.data(); }

  std::string_view view() const { return view_; }

 private:
  std::string_view view_;
};

}  // namespace base

#endif  // BASE_STRINGS_STRING_PIECE_H_
