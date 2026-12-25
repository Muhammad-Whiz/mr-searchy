// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_omnibox_resolver.h"

#include "testing/gtest/include/gtest/gtest.h"
#include "url/gurl.h"

namespace blackbox {

TEST(BlackboxOmniboxResolverTest, FullUrlNavigatesDirectly) {
  const auto t = BlackboxResolveOmniboxInput("https://example.com/page", BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kUrl);
  EXPECT_EQ(t.url, GURL("https://example.com/page"));
}

TEST(BlackboxOmniboxResolverTest, BareHostUpgradesToHttps) {
  const auto t = BlackboxResolveOmniboxInput("example.com", BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kUrlMissingScheme);
  EXPECT_EQ(t.url, GURL("https://example.com/"));
}

TEST(BlackboxOmniboxResolverTest, SearchQueryGoesToDefaultEngine) {
  const auto t = BlackboxResolveOmniboxInput("best pizza in berlin", BlackboxSearchEngine::kDuckDuckGo);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kSearch);
  EXPECT_EQ(t.engine, BlackboxSearchEngine::kDuckDuckGo);
  EXPECT_TRUE(t.url.spec().starts_with("https://duckduckgo.com/?q="));
  EXPECT_NE(t.url.spec().find("best+pizza"), std::string::npos);
}

TEST(BlackboxOmniboxResolverTest, BangOverridesDefaultEngine) {
  const auto t = BlackboxResolveOmniboxInput("!d privacy news", BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kSearch);
  EXPECT_EQ(t.engine, BlackboxSearchEngine::kDuckDuckGo);
  EXPECT_TRUE(t.url.spec().starts_with("https://duckduckgo.com/?q="));
}

TEST(BlackboxOmniboxResolverTest, BangWithoutSpaceIsAQuery) {
  const auto t = BlackboxResolveOmniboxInput("!design ideas", BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kSearch);
  EXPECT_EQ(t.engine, BlackboxSearchEngine::kGoogle);
  EXPECT_NE(t.url.spec().find("!design"), std::string::npos);
}

TEST(BlackboxOmniboxResolverTest, BareBangOpensEngineHome) {
  const auto t = BlackboxResolveOmniboxInput("!b", BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kUrl);
  EXPECT_EQ(t.url, GURL("https://search.brave.com/"));
}

TEST(BlackboxOmniboxResolverTest, IpLiteralNavigates) {
  const auto t = BlackboxResolveOmniboxInput("192.168.1.40", BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kUrlMissingScheme);
  EXPECT_EQ(t.url, GURL("https://192.168.1.40/"));
}

TEST(BlackboxOmniboxResolverTest, HostDetectionRejectsSentences) {
  EXPECT_FALSE(BlackboxInputLooksLikeHost("what is the weather"));
  EXPECT_FALSE(BlackboxInputLooksLikeHost(""));
  EXPECT_FALSE(BlackboxInputLooksLikeHost("nospacehere"));
  EXPECT_TRUE(BlackboxInputLooksLikeHost("kernel.org"));
  EXPECT_TRUE(BlackboxInputLooksLikeHost("localhost"));
}

TEST(BlackboxOmniboxResolverTest, EmptyInputIsNeutralSearch) {
  const auto t = BlackboxResolveOmniboxInput("", BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(t.kind, BlackboxNavigationKind::kSearch);
  EXPECT_FALSE(t.url.is_valid());
}

TEST(BlackboxOmniboxResolverTest, AllEnginesHaveTemplates) {
  for (BlackboxSearchEngine e :
       {BlackboxSearchEngine::kGoogle, BlackboxSearchEngine::kDuckDuckGo,
        BlackboxSearchEngine::kBing, BlackboxSearchEngine::kBrave,
        BlackboxSearchEngine::kStartpage, BlackboxSearchEngine::kEcosia}) {
    const GURL url = BlackboxBuildSearchUrl(e, "x");
    EXPECT_TRUE(url.is_valid()) << static_cast<int>(e);
    EXPECT_TRUE(url.SchemeIs("https")) << static_cast<int>(e);
  }
}

TEST(BlackboxOmniboxResolverTest, EveryEngineHasAHttsOriginForIntentWarmup) {
  for (BlackboxSearchEngine e :
       {BlackboxSearchEngine::kGoogle, BlackboxSearchEngine::kDuckDuckGo,
        BlackboxSearchEngine::kBing, BlackboxSearchEngine::kBrave,
        BlackboxSearchEngine::kStartpage, BlackboxSearchEngine::kEcosia}) {
    const GURL origin = BlackboxEngineOriginURL(e);
    EXPECT_TRUE(origin.is_valid()) << "engine " << static_cast<int>(e);
    EXPECT_TRUE(origin.SchemeIs("https")) << "engine " << static_cast<int>(e);
    EXPECT_FALSE(origin.host().empty()) << "engine " << static_cast<int>(e);
  }
  EXPECT_EQ(BlackboxEngineOriginURL(BlackboxSearchEngine::kDuckDuckGo),
            GURL("https://duckduckgo.com/"));
}
}  // namespace blackbox
