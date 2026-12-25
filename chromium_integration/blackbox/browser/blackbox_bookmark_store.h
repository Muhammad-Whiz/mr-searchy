// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox bookmark store — M1 bookmark foundation (roadmap task 1.7).
// Pure, unit-tested storage policy: identity, de-duplication, ordering and
// search. The Chromium-side persistence (prefs-backed) is part of the M1
// views wiring on the build host; the *rules* of the store live here so the
// same unit tests run on the host target (blackbox_unittests) and in the
// portable CI gate today.
//
// Policy decisions encoded (and test-pinned):
//   * Identity = normalized spec of the GURL (scheme://host/path?query#ref
//     with a trailing slash dropped, never a re-encode). Bookmarking
//     "https://example.com/" and "https://example.com" is ONE entry.
//   * Titles are trimmed; an empty title falls back to the host.
//   * Entries are newest-first for display; ids are stable and monotonic.
//   * The store has a hard cap (500) — oldest entries are evicted when the
//     cap would be exceeded, so a runaway importer cannot bloat prefs.

#ifndef CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_BOOKMARK_STORE_H_
#define CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_BOOKMARK_STORE_H_

#include <stdint.h>

#include <string>
#include <vector>

#include "url/gurl.h"

namespace blackbox {

struct BlackboxBookmark {
  uint64_t id = 0;
  GURL url;
  std::string title;
};

class BlackboxBookmarkStore {
 public:
  BlackboxBookmarkStore();

  // Adds (or moves to front when the URL already exists). Returns the entry
  // id. `title` is trimmed; empty titles fall back to the URL host.
  uint64_t Add(const GURL& url, const std::string& title);

  // Toggles: adds when absent, removes when present. Returns the id when the
  // entry now exists, 0 when it was removed.
  uint64_t Toggle(const GURL& url, const std::string& title);

  // Removes by id. Returns false when the id is unknown.
  bool Remove(uint64_t id);

  bool Contains(const GURL& url) const;

  // Newest-first display order.
  const std::vector<BlackboxBookmark>& All() const;

  // Case-insensitive substring match across title and URL spec.
  std::vector<BlackboxBookmark> Search(const std::string& query) const;

  size_t Count() const;
  void Clear();

  // Key function of identity; exposed for tests and for the bookmark bar's
  // active-tab highlight logic.
  static std::string BookmarkKey(const GURL& url);

  static constexpr size_t kMaxEntries = 500;

 private:
  uint64_t next_id_ = 1;
  std::vector<BlackboxBookmark> entries_;  // front = newest
};

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_BOOKMARK_STORE_H_
