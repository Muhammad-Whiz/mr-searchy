// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox omnibox resolver — the navigation decision for the address bar.
// Classifies omnibox input as a direct URL, a URL missing only its scheme
// ("example.com" -> https), or a search query, and produces the navigation
// target. Pure and unit-testable; the views layer (M2 patch) forwards the
// result to WebContents::GetController().LoadURL().
//
// This intentionally implements a small, explainable policy — not the full
// upstream omnibox ranking. Upstream handles suggestions/ranking; we handle
// the *decision* (URL or search) consistently and predictably, with search
// engine templates for one-keystroke engine switching ("!d weather" searches
// DuckDuckGo).

#ifndef CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_OMNIBOX_RESOLVER_H_
#define CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_OMNIBOX_RESOLVER_H_

#include <optional>
#include <string>

#include "url/gurl.h"

namespace blackbox {

enum class BlackboxSearchEngine {
  kGoogle,      // default
  kDuckDuckGo,  // privacy-focused default alternative
  kBing,
  kBrave,
  kStartpage,
  kEcosia,
};

// Origin of the search engine's query endpoint (scheme://host/ form) —
// the warm-up target the net accelerator uses for search-intent planning.
GURL BlackboxEngineOriginURL(BlackboxSearchEngine engine);

// Bang prefixes: "!d " -> DuckDuckGo, "!b " -> Brave, "!s " -> Startpage,
// "!e " -> Ecosia, "!g " -> Google (explicit).
// Returns nullopt when the input has no bang.
std::optional<BlackboxSearchEngine> BlackboxOmniboxBangEngine(
    const std::string& input);

enum class BlackboxNavigationKind {
  kUrl,            // navigate directly (has scheme, valid URL)
  kUrlMissingScheme, // "example.com" -> https://example.com
  kSearch,         // treat input as a query
};

struct BlackboxNavigationTarget {
  BlackboxNavigationKind kind;
  GURL url;                  // final destination for kUrl/kUrlMissingScheme/kSearch
  BlackboxSearchEngine engine;     // meaningful for kSearch
  std::string query;         // meaningful for kSearch
};

// Resolve omnibox input to a navigation target. `default_engine` applies when
// the input is a query without a bang.
BlackboxNavigationTarget BlackboxResolveOmniboxInput(
    const std::string& input,
    BlackboxSearchEngine default_engine);

// Query URL template per engine (documented, single place).
GURL BlackboxBuildSearchUrl(BlackboxSearchEngine engine, const std::string& query);

// True when the input "looks like a host": no spaces, contains at least one
// dot with a plausible TLD, or is an explicit IP literal / "localhost".
bool BlackboxInputLooksLikeHost(const std::string& input);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_OMNIBOX_RESOLVER_H_
