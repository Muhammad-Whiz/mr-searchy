// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_bookmark_store.h"

#include <algorithm>

#include "base/strings/string_util.h"

namespace blackbox {

namespace {

std::string TrimCopy(const std::string& s) {
  size_t begin = 0;
  size_t end = s.size();
  while (begin < end &&
         (s[begin] == ' ' || s[begin] == '\t' || s[begin] == '\n' ||
          s[begin] == '\r')) {
    ++begin;
  }
  while (end > begin &&
         (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\n' ||
          s[end - 1] == '\r')) {
    --end;
  }
  return s.substr(begin, end - begin);
}

std::string DropTrailingSlash(const std::string& path) {
  if (path.size() > 1 && path.back() == '/') {
    return path.substr(0, path.size() - 1);
  }
  return path;
}

}  // namespace

BlackboxBookmarkStore::BlackboxBookmarkStore() = default;

std::string BlackboxBookmarkStore::BookmarkKey(const GURL& url) {
  if (!url.is_valid()) {
    return std::string();
  }
  // Normalized spec: scheme + host + path(no trailing slash) + query + ref.
  // GURL's spec() is already canonicalized; the trailing-slash drop is the
  // one user-visible normalization beyond it.
  std::string key = DropTrailingSlash(url.spec());
  return key;
}

uint64_t BlackboxBookmarkStore::Add(const GURL& url, const std::string& title) {
  if (!url.is_valid()) {
    return 0;
  }
  const std::string key = BookmarkKey(url);
  // De-duplicate: refresh the existing entry to the front, update the title.
  for (auto it = entries_.begin(); it != entries_.end(); ++it) {
    if (BookmarkKey(it->url) == key) {
      BlackboxBookmark existing = *it;
      std::string trimmed = TrimCopy(title);
      if (!trimmed.empty()) {
        existing.title = trimmed;
      }
      entries_.erase(it);
      entries_.insert(entries_.begin(), existing);
      return existing.id;
    }
  }
  BlackboxBookmark entry;
  entry.id = next_id_++;
  entry.url = url;
  entry.title = TrimCopy(title);
  if (entry.title.empty()) {
    entry.title = url.host();
  }
  entries_.insert(entries_.begin(), entry);
  if (entries_.size() > kMaxEntries) {
    entries_.pop_back();  // evict oldest
  }
  return entry.id;
}

uint64_t BlackboxBookmarkStore::Toggle(const GURL& url, const std::string& title) {
  if (!url.is_valid()) {
    return 0;
  }
  const std::string key = BookmarkKey(url);
  for (auto it = entries_.begin(); it != entries_.end(); ++it) {
    if (BookmarkKey(it->url) == key) {
      entries_.erase(it);
      return 0;  // contract: 0 signals "now removed"
    }
  }
  return Add(url, title);
}

bool BlackboxBookmarkStore::Remove(uint64_t id) {
  for (auto it = entries_.begin(); it != entries_.end(); ++it) {
    if (it->id == id) {
      entries_.erase(it);
      return true;
    }
  }
  return false;
}

bool BlackboxBookmarkStore::Contains(const GURL& url) const {
  const std::string key = BookmarkKey(url);
  for (const auto& e : entries_) {
    if (BookmarkKey(e.url) == key) {
      return true;
    }
  }
  return false;
}

const std::vector<BlackboxBookmark>& BlackboxBookmarkStore::All() const {
  return entries_;
}

std::vector<BlackboxBookmark> BlackboxBookmarkStore::Search(
    const std::string& query) const {
  std::vector<BlackboxBookmark> hits;
  const std::string q = base::ToLowerASCII(query);
  if (q.empty()) {
    return hits;
  }
  for (const auto& e : entries_) {
    if (base::ToLowerASCII(e.title).find(q) != std::string::npos ||
        base::ToLowerASCII(e.url.spec()).find(q) != std::string::npos) {
      hits.push_back(e);
    }
  }
  return hits;
}

size_t BlackboxBookmarkStore::Count() const {
  return entries_.size();
}

void BlackboxBookmarkStore::Clear() {
  entries_.clear();
}

}  // namespace blackbox
