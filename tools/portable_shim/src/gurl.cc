// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// GURL shim implementation — see gurl.h for the exact replicated semantics.

#include "url/gurl.h"

#include <algorithm>
#include <cctype>

namespace url {

namespace {

std::string ToLowerAscii(const std::string& s) {
  std::string out = s;
  std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return out;
}

bool IsSchemeChar(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) || c == '+' ||
         c == '-' || c == '.';
}

}  // namespace

GURL::GURL() = default;

GURL::GURL(const std::string& url_string) {
  Parse(url_string);
}

GURL::GURL(const char* url_string) {
  if (url_string) {
    Parse(url_string);
  }
}

void GURL::Parse(const std::string& input) {
  valid_ = false;
  scheme_.clear();
  host_.clear();
  port_.clear();
  path_.clear();
  query_.clear();
  ref_.clear();
  spec_.clear();

  // Trim surrounding whitespace like canonical URLs typically arrive.
  size_t start = input.find_first_not_of(" \t\r\n");
  if (start == std::string::npos) {
    return;
  }
  size_t end = input.find_last_not_of(" \t\r\n");
  std::string text = input.substr(start, end - start + 1);

  // scheme://...
  const size_t scheme_sep = text.find("://");
  if (scheme_sep == std::string::npos || scheme_sep == 0) {
    return;
  }
  scheme_ = ToLowerAscii(text.substr(0, scheme_sep));
  for (const char c : scheme_) {
    if (c == '-' || c == '+' || c == '.') {
      continue;
    }
    if (!IsSchemeChar(c)) {
      return;
    }
  }
  if (!IsSchemeChar(scheme_[0])) {
    return;
  }

  const size_t authority_start = scheme_sep + 3;
  size_t path_start = text.find_first_of("/?#", authority_start);
  std::string authority = text.substr(authority_start, path_start == std::string::npos
                                                        ? std::string::npos
                                                        : path_start - authority_start);
  std::string tail;
  if (path_start != std::string::npos) {
    tail = text.substr(path_start);
  }

  // Drop userinfo.
  const size_t at = authority.rfind('@');
  if (at != std::string::npos) {
    authority = authority.substr(at + 1);
  }

  // host[:port], IPv6 [host]:port.
  if (!authority.empty() && authority.front() == '[') {
    const size_t close = authority.find(']');
    if (close == std::string::npos) {
      return;
    }
    host_ = authority.substr(0, close + 1);  // keep brackets, like GURL host()
    if (close + 1 < authority.size() && authority[close + 1] == ':') {
      port_ = authority.substr(close + 2);
    }
  } else {
    const size_t colon = authority.rfind(':');
    if (colon == std::string::npos) {
      host_ = authority;
    } else {
      host_ = authority.substr(0, colon);
      port_ = authority.substr(colon + 1);
    }
  }
  host_ = ToLowerAscii(host_);

  // Empty host is invalid for the schemes this browser uses.
  if (host_.empty()) {
    return;
  }

  // Split tail into path / query / ref.
  std::string path_part = tail;
  const size_t ref_sep = path_part.find('#');
  if (ref_sep != std::string::npos) {
    ref_ = path_part.substr(ref_sep + 1);
    path_part = path_part.substr(0, ref_sep);
  }
  const size_t query_sep = path_part.find('?');
  if (query_sep != std::string::npos) {
    query_ = path_part.substr(query_sep + 1);
    path_part = path_part.substr(0, query_sep);
  }
  path_ = path_part.empty() ? "/" : path_part;

  spec_ = scheme_ + "://" + host_;
  if (!port_.empty()) {
    spec_ += ":" + port_;
  }
  spec_ += path_;
  if (!query_.empty()) {
    spec_ += "?" + query_;
  }
  if (!ref_.empty()) {
    spec_ += "#" + ref_;
  }
  valid_ = true;
}

bool GURL::SchemeIs(std::string lower_case_scheme) const {
  return valid_ && scheme_ == lower_case_scheme;
}

bool GURL::SchemeIsHTTPOrHTTPS() const {
  return valid_ && (scheme_ == "http" || scheme_ == "https");
}

GURL GURL::GetOrigin() const {
  if (!valid_) {
    return GURL();
  }
  GURL origin;
  origin.scheme_ = scheme_;
  origin.host_ = host_;
  // Default ports are omitted from the origin, like upstream.
  const bool default_port =
      (scheme_ == "https" && port_ == "443") ||
      (scheme_ == "http" && port_ == "80");
  if (!default_port && !port_.empty()) {
    origin.port_ = port_;
  }
  origin.path_ = "/";
  origin.valid_ = true;
  origin.spec_ = origin.scheme_ + "://" + origin.host_;
  if (!origin.port_.empty()) {
    origin.spec_ += ":" + origin.port_;
  }
  origin.spec_ += "/";
  return origin;
}

}  // namespace url
