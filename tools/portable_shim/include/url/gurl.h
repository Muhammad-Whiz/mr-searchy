// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL GURL shim — host-independent execution of pure-logic unit tests.
//
// Implements exactly the subset of url::GURL the pure decision modules use:
//   is_valid(), spec(), SchemeIs(s), SchemeIsHTTPOrHTTPS(), host(),
//   GetOrigin().
//
// Semantics replicated (subset, documented honestly):
//   * scheme and host are lower-cased;
//   * a URL is valid iff it is scheme://host[/path][?query][#fragment] with
//     a non-empty host (https/http form; other schemes still parse);
//   * spec() returns the normalized form with a "/" path default;
//   * GetOrigin().spec() is scheme://host[:port]/ — default ports (http 80,
//     https 443) omitted, trailing slash always present;
//   * userinfo (user:pass@) is parsed and dropped from spec(), matching
//     GURL's canonicalization behavior.
//
// NOT replicated: full RFC 3986 canonicalization, IDN/punycode, percent
// normalization, IPv6 scope IDs, query/ref escaping quirks. The authoritative
// URL semantics remain real GURL on the build host.
#ifndef URL_GURL_H_
#define URL_GURL_H_

#include <string>

namespace url {

class GURL {
 public:
  GURL();
  explicit GURL(const std::string& url_string);
  explicit GURL(const char* url_string);

  bool is_valid() const { return valid_; }
  const std::string& spec() const { return spec_; }

  bool has_scheme() const { return valid_ && !scheme_.empty(); }
  bool has_host() const { return valid_ && !host_.empty(); }
  bool SchemeIs(std::string lower_case_scheme) const;
  bool SchemeIsFile() const { return valid_ && scheme_ == "file"; }
  bool SchemeIsHTTPOrHTTPS() const;

  std::string host() const { return host_; }
  std::string port() const { return port_; }

  // scheme://host[:port]/ (default port omitted). Invalid input yields an
  // invalid GURL, like upstream.
  GURL GetOrigin() const;

  // Upstream GURL compares canonical specs.
  friend bool operator==(const GURL& a, const GURL& b) {
    return a.valid_ == b.valid_ && a.spec_ == b.spec_;
  }
  friend bool operator!=(const GURL& a, const GURL& b) { return !(a == b); }

 private:
  void Parse(const std::string& input);

  std::string spec_;
  std::string scheme_;
  std::string host_;
  std::string port_;
  std::string path_;
  std::string query_;
  std::string ref_;
  bool valid_ = false;
};

}  // namespace url

// Upstream url/gurl.h keeps a top-level alias so browser code can write
// `GURL(...)` unqualified; the shim mirrors that.
using url::GURL;

#endif  // URL_GURL_H_
