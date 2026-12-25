// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_omnibox_resolver.h"

#include <algorithm>

#include "base/strings/escape.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"
#include "url/gurl.h"

namespace blackbox {

namespace {

constexpr const char* kGoogleQuery =
    "https://www.google.com/search?q=";
constexpr const char* kDuckDuckGoQuery =
    "https://duckduckgo.com/?q=";
constexpr const char* kBingQuery = "https://www.bing.com/search?q=";
constexpr const char* kBraveQuery = "https://search.brave.com/search?q=";
constexpr const char* kStartpageQuery =
    "https://www.startpage.com/sp/search?query=";
constexpr const char* kEcosiaQuery = "https://www.ecosia.org/search?q=";

const char* TemplateFor(BlackboxSearchEngine engine) {
  switch (engine) {
    case BlackboxSearchEngine::kGoogle:    return kGoogleQuery;
    case BlackboxSearchEngine::kDuckDuckGo: return kDuckDuckGoQuery;
    case BlackboxSearchEngine::kBing:      return kBingQuery;
    case BlackboxSearchEngine::kBrave:     return kBraveQuery;
    case BlackboxSearchEngine::kStartpage: return kStartpageQuery;
    case BlackboxSearchEngine::kEcosia:    return kEcosiaQuery;
  }
  return kGoogleQuery;
}

const char* HomeFor(BlackboxSearchEngine engine) {
  switch (engine) {
    case BlackboxSearchEngine::kGoogle:    return "https://www.google.com/";
    case BlackboxSearchEngine::kDuckDuckGo: return "https://duckduckgo.com/";
    case BlackboxSearchEngine::kBing:      return "https://www.bing.com/";
    case BlackboxSearchEngine::kBrave:     return "https://search.brave.com/";
    case BlackboxSearchEngine::kStartpage: return "https://www.startpage.com/";
    case BlackboxSearchEngine::kEcosia:    return "https://www.ecosia.org/";
  }
  return "https://www.google.com/";
}

}  // namespace

GURL BlackboxEngineOriginURL(BlackboxSearchEngine engine) {
  // The home URLs are scheme://host/ — already canonical origins; deriving
  // them here keeps the template table the single source of truth.
  return GURL(HomeFor(engine));
}

std::optional<BlackboxSearchEngine> BlackboxOmniboxBangEngine(const std::string& input) {
  static const struct {
    const char* bang;
    BlackboxSearchEngine engine;
    size_t bang_size;
  } kBangs[] = {
      {"!d", BlackboxSearchEngine::kDuckDuckGo, 2},
      {"!b", BlackboxSearchEngine::kBrave, 2},
      {"!s", BlackboxSearchEngine::kStartpage, 2},
      {"!e", BlackboxSearchEngine::kEcosia, 2},
      {"!g", BlackboxSearchEngine::kGoogle, 2},
  };
  const std::string trimmed = base::TrimWhitespaceASCII(
      input, base::TRIM_LEADING)
      .as_string();
  // Case-insensitive, longest prefix first is unnecessary (all 2 chars).
  for (const auto& entry : kBangs) {
    if (base::StartsWith(trimmed, entry.bang,
                         base::CompareCase::INSENSITIVE_ASCII)) {
      // Word boundary: a bang is "!", the letter, then end-of-input or
      // whitespace. "!design ideas" is a QUERY for "!design ideas", not a
      // "!d" bang for "esign ideas" (caught by the portable gate).
      if (trimmed.length() > entry.bang_size &&
          !base::IsAsciiWhitespace(trimmed[entry.bang_size])) {
        continue;
      }
      // A bang is a bang only when followed by whitespace or end-of-input,
      // so "!design" is a search for "!design", not an engine switch.
      const size_t bang_len = 2;
      if (trimmed.size() == bang_len ||
          base::IsAsciiWhitespace(trimmed[bang_len])) {
        return entry.engine;
      }
    }
  }
  return std::nullopt;
}

GURL BlackboxBuildSearchUrl(BlackboxSearchEngine engine, const std::string& query) {
  return GURL(std::string(TemplateFor(engine)) +
              base::EscapeUrlEncodedData(query, true));
}

bool BlackboxInputLooksLikeHost(const std::string& input) {
  const std::string trimmed = base::TrimWhitespaceASCII(
      input, base::TRIM_ALL).as_string();
  if (trimmed.empty() || base::ContainsWhitespace(trimmed)) {
    return false;
  }
  const std::string lower = base::ToLowerASCII(trimmed);
  if (lower == "localhost") {
    return true;
  }
  // Scheme present: host decision is made by URL parsing, not here.
  if (lower.find("://") != std::string::npos) {
    return true;
  }
  // IPv4 literal.
  std::vector<std::string> octets = base::SplitString(
      lower, ".", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
  if (octets.size() == 4) {
    bool all_numeric = true;
    for (const std::string& o : octets) {
      if (!std::all_of(o.begin(), o.end(), ::isdigit)) {
        all_numeric = false;
        break;
      }
    }
    if (all_numeric) {
      return true;
    }
  }
  // "host.tld": a dot with a 2+ char alpha TLD suffix.
  const size_t last_dot = lower.rfind('.');
  if (last_dot == std::string::npos || last_dot + 2 >= lower.size()) {
    return false;
  }
  const std::string tld = lower.substr(last_dot + 1);
  return std::all_of(tld.begin(), tld.end(),
                     [](char c) { return ::isalpha(static_cast<unsigned char>(c)); });
}

BlackboxNavigationTarget BlackboxResolveOmniboxInput(
    const std::string& input,
    BlackboxSearchEngine default_engine) {
  const std::string trimmed = base::TrimWhitespaceASCII(
      input, base::TRIM_ALL).as_string();

  // Empty input: neutral search with empty query — the views layer suppresses
  // navigation on empty, this target exists for diagnostics only.
  if (trimmed.empty()) {
    return {BlackboxNavigationKind::kSearch, GURL(), default_engine, std::string()};
  }

  // 1. explicit bang wins over everything.
  if (auto bang = BlackboxOmniboxBangEngine(trimmed)) {
    // Strip "!x " prefix; a bare bang navigates that engine's home page.
    std::string rest = trimmed.substr(2);
    rest = base::TrimWhitespaceASCII(rest, base::TRIM_ALL).as_string();
    if (rest.empty()) {
      return {BlackboxNavigationKind::kUrl, GURL(HomeFor(*bang)), *bang,
              std::string()};
    }
    return {BlackboxNavigationKind::kSearch, BlackboxBuildSearchUrl(*bang, rest), *bang,
            rest};
  }

  // 2. full URL with scheme (http/https/file/about/etc.).
  const GURL parsed(trimmed);
  if (parsed.is_valid() && parsed.has_scheme() &&
      (parsed.SchemeIsHTTPOrHTTPS() || parsed.SchemeIsFile() ||
       parsed.SchemeIs("about") || parsed.SchemeIs("chrome"))) {
    return {BlackboxNavigationKind::kUrl, parsed, default_engine, std::string()};
  }

  // 3. host-like input missing its scheme -> https (fall back happens at the
  // network layer via the HTTPS-First assist; no insecure speculation).
  if (BlackboxInputLooksLikeHost(trimmed)) {
    GURL upgraded("https://" + trimmed);
    if (upgraded.is_valid() && upgraded.has_host()) {
      return {BlackboxNavigationKind::kUrlMissingScheme, upgraded, default_engine,
              std::string()};
    }
  }

  // 4. search.
  return {BlackboxNavigationKind::kSearch, BlackboxBuildSearchUrl(default_engine, trimmed),
          default_engine, trimmed};
}

}  // namespace blackbox
