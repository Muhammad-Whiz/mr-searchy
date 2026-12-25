// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_bookmark_store.h"

#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"

namespace blackbox {

TEST(BlackboxBookmarkStoreTest, AddDeduplicatesByNormalizedUrl) {
  BlackboxBookmarkStore store;
  const uint64_t id1 = store.Add(GURL("https://example.com/"), "Example");
  const uint64_t id2 = store.Add(GURL("https://example.com"), "Example home");
  // Trailing-slash forms are the SAME bookmark; id is stable, title updated.
  EXPECT_EQ(id1, id2);
  EXPECT_EQ(store.Count(), 1u);
  EXPECT_EQ(store.All()[0].title, "Example home");
  EXPECT_TRUE(store.Contains(GURL("https://example.com/")));
}

TEST(BlackboxBookmarkStoreTest, RejectsInvalidUrls) {
  BlackboxBookmarkStore store;
  EXPECT_EQ(store.Add(GURL(std::string()), "x"), 0u);
  EXPECT_EQ(store.Toggle(GURL("not a url"), "x"), 0u);
  EXPECT_EQ(store.Count(), 0u);
}

TEST(BlackboxBookmarkStoreTest, ToggleAddsThenRemoves) {
  BlackboxBookmarkStore store;
  const GURL url("https://blackbox.test/page?a=1");
  const uint64_t id = store.Toggle(url, "Page");
  EXPECT_NE(id, 0u);
  EXPECT_TRUE(store.Contains(url));
  EXPECT_EQ(store.Toggle(url, "Page"), 0u);  // removed, id 0 signals removal
  EXPECT_FALSE(store.Contains(url));
  EXPECT_EQ(store.Count(), 0u);
}

TEST(BlackboxBookmarkStoreTest, NewestFirstOrderingAndStableIds) {
  BlackboxBookmarkStore store;
  store.Add(GURL("https://a.test/"), "A");
  store.Add(GURL("https://b.test/"), "B");
  const uint64_t c_id = store.Add(GURL("https://c.test/"), "C");
  EXPECT_EQ(store.All()[0].url.host(), "c.test");
  EXPECT_EQ(store.All()[2].url.host(), "a.test");
  // Re-adding A refreshes it to the front but keeps its id.
  store.Add(GURL("https://a.test/"), "A again");
  EXPECT_EQ(store.All()[0].url.host(), "a.test");
  EXPECT_TRUE(store.Remove(c_id));
  EXPECT_FALSE(store.Remove(c_id));  // already gone
  EXPECT_EQ(store.Count(), 2u);
}

TEST(BlackboxBookmarkStoreTest, SearchIsCaseInsensitiveAcrossTitleAndUrl) {
  BlackboxBookmarkStore store;
  store.Add(GURL("https://docs.chromium.org/home"), "Chromium Docs");
  store.Add(GURL("https://github.com/Muhammad-Whiz"), "GitHub");
  EXPECT_EQ(store.Search("chromium").size(), 1u);
  EXPECT_EQ(store.Search("CHROMIUM").size(), 1u);
  EXPECT_EQ(store.Search("github.com").size(), 1u);
  EXPECT_EQ(store.Search("").size(), 0u);  // empty query matches nothing
  EXPECT_EQ(store.Search("zzz").size(), 0u);
}

TEST(BlackboxBookmarkStoreTest, EmptyTitleFallsBackToHost) {
  BlackboxBookmarkStore store;
  store.Add(GURL("https://fallback.test/"), "   ");
  EXPECT_EQ(store.All()[0].title, "fallback.test");
}

TEST(BlackboxBookmarkStoreTest, CapEvictsOldestEntries) {
  BlackboxBookmarkStore store;
  for (size_t i = 0; i < BlackboxBookmarkStore::kMaxEntries + 10; ++i) {
    store.Add(GURL("https://p" + std::to_string(i) + ".test/"), "p");
  }
  EXPECT_EQ(store.Count(), BlackboxBookmarkStore::kMaxEntries);
  // The 10 oldest (p0..p9) were evicted, newest survive.
  EXPECT_FALSE(store.Contains(GURL("https://p0.test/")));
  EXPECT_TRUE(store.Contains(GURL("https://p509.test/")));
}

TEST(BlackboxBookmarkStoreTest, ClearRemovesEverything) {
  BlackboxBookmarkStore store;
  store.Add(GURL("https://x.test/"), "X");
  store.Clear();
  EXPECT_EQ(store.Count(), 0u);
}

}  // namespace blackbox
