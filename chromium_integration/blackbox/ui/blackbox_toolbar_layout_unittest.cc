// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_toolbar_layout.h"

#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

namespace blackbox {

namespace {

bool LayoutHasSlot(const BlackboxToolbarLayout& l, BlackboxToolbarSlot s) {
  for (const auto h : l.hidden_slots) {
    if (h == s) {
      return false;
    }
  }
  return true;
}

}  // namespace

TEST(BlackboxToolbarLayoutTest, OmniboxDominatesAtDesktopWidths) {
  // Hierarchy contract: at 1280px the omnibox owns >= 40% of inner width.
  BlackboxToolbarRequest req;
  req.window_width_px = 1280;
  const BlackboxToolbarLayout l = SolveToolbarLayout(req);
  EXPECT_GE(l.omnibox.width, kOmniboxMinWidthPx);
  EXPECT_GE(l.omnibox_share, kOmniboxHierarchyShare);
  EXPECT_EQ(l.toolbar_height, kToolbarHeightPx);
}

TEST(BlackboxToolbarLayoutTest, OmniboxNeverBelowHardMinimum) {
  const int widths[] = {1280, 960, 800, 640, 500, kMinWindowWidthPx};
  for (const int w : widths) {
    BlackboxToolbarRequest req;
    req.window_width_px = w;
    const BlackboxToolbarLayout l = SolveToolbarLayout(req);
    EXPECT_GE(l.omnibox.width, kOmniboxMinWidthPx) << "width " << w;
    EXPECT_GT(l.omnibox_share, 0.0) << "width " << w;
  }
}

TEST(BlackboxToolbarLayoutTest, CollapseOrderIsStarThenNavTrio) {
  // At 520px with an active download: the star collapses first, the nav trio
  // second; the ACTIVE download button never collapses.
  const auto narrow = SlotsHiddenAtWidth(520, true, true);
  ASSERT_EQ(narrow.size(), 4u);
  EXPECT_EQ(narrow[0], BlackboxToolbarSlot::kBookmarkStar);
  EXPECT_EQ(narrow[1], BlackboxToolbarSlot::kBack);
  EXPECT_EQ(narrow[2], BlackboxToolbarSlot::kForward);
  EXPECT_EQ(narrow[3], BlackboxToolbarSlot::kReload);
  bool downloads_hidden = false;
  for (const auto h : narrow) {
    if (h == BlackboxToolbarSlot::kDownloads) {
      downloads_hidden = true;
    }
  }
  EXPECT_FALSE(downloads_hidden);

  // At 1280px nothing is hidden.
  const auto wide = SlotsHiddenAtWidth(1280, true, true);
  EXPECT_TRUE(wide.empty());

  // The menu never collapses at any legal width.
  const auto menu_check = SlotsHiddenAtWidth(kMinWindowWidthPx, true, false);
  for (const auto h : menu_check) {
    EXPECT_NE(h, BlackboxToolbarSlot::kMenu);
  }
}

TEST(BlackboxToolbarLayoutTest, NavButtonsFixedSizeAtEveryWidth) {
  const int widths[] = {1280, 960, 600, 500};
  for (const int w : widths) {
    BlackboxToolbarRequest req;
    req.window_width_px = w;
    const BlackboxToolbarLayout l = SolveToolbarLayout(req);
    if (LayoutHasSlot(l, BlackboxToolbarSlot::kBack)) {
      EXPECT_EQ(l.back.width, kNavButtonPx) << "width " << w;
      EXPECT_EQ(l.forward.width, kNavButtonPx) << "width " << w;
      EXPECT_EQ(l.reload.width, kNavButtonPx) << "width " << w;
    }
  }
}

TEST(BlackboxToolbarLayoutTest, GlassLevelNeverReflowsLayout) {
  BlackboxToolbarRequest a;
  a.window_width_px = 1280;
  a.glass = BlackboxGlassLevel::kOpaque;
  BlackboxToolbarRequest b = a;
  b.glass = BlackboxGlassLevel::kClearGlass;
  const BlackboxToolbarLayout la = SolveToolbarLayout(a);
  const BlackboxToolbarLayout lb = SolveToolbarLayout(b);
  EXPECT_EQ(la.omnibox.width, lb.omnibox.width);
  EXPECT_EQ(la.omnibox.x, lb.omnibox.x);
  EXPECT_EQ(la.hidden_slots.size(), lb.hidden_slots.size());
}

TEST(BlackboxToolbarLayoutTest, DenseModeShrinksHeightOnly) {
  BlackboxToolbarRequest req;
  req.window_width_px = 1280;
  req.dense_mode = true;
  const BlackboxToolbarLayout l = SolveToolbarLayout(req);
  EXPECT_EQ(l.toolbar_height, kToolbarHeightDensePx);
  EXPECT_GT(l.toolbar_height, kNavButtonPx / 2);
}

TEST(BlackboxToolbarLayoutTest, FocusOrderPinsOmniboxFirst) {
  const auto order = ToolbarFocusOrder();
  ASSERT_EQ(order.size(), 7u);
  EXPECT_EQ(order[0], BlackboxToolbarSlot::kOmnibox);
  EXPECT_EQ(order[1], BlackboxToolbarSlot::kBack);
  EXPECT_EQ(order[order.size() - 1], BlackboxToolbarSlot::kMenu);
}

TEST(BlackboxToolbarLayoutTest, SpacingScaleIsTheOnlyLegalScale) {
  EXPECT_TRUE(IsLegalSpacing(4));
  EXPECT_TRUE(IsLegalSpacing(8));
  EXPECT_TRUE(IsLegalSpacing(12));
  EXPECT_TRUE(IsLegalSpacing(16));
  EXPECT_TRUE(IsLegalSpacing(24));
  EXPECT_FALSE(IsLegalSpacing(6));
  EXPECT_FALSE(IsLegalSpacing(10));
  EXPECT_FALSE(IsLegalSpacing(0));
}

TEST(BlackboxToolbarLayoutTest, UnsatisfiableWidthDegradesToOmniboxOnly) {
  BlackboxToolbarRequest req;
  req.window_width_px = 200;
  const BlackboxToolbarLayout l = SolveToolbarLayout(req);
  EXPECT_EQ(l.hidden_slots.size(), 6u);
  EXPECT_GT(l.omnibox.width, 0);
  EXPECT_DOUBLE_EQ(l.omnibox_share, 1.0);
}

TEST(BlackboxToolbarLayoutTest, OmniboxDominanceHoldsWithDownloadsActive) {
  // The hierarchy share must survive an active download button on desktop
  // widths; the download button renders but the omnibox still owns >= 40%.
  BlackboxToolbarRequest req;
  req.window_width_px = 1280;
  req.downloads_active = true;
  const BlackboxToolbarLayout l = SolveToolbarLayout(req);
  EXPECT_TRUE(LayoutHasSlot(l, BlackboxToolbarSlot::kDownloads));
  EXPECT_GE(l.omnibox_share, kOmniboxHierarchyShare);
}

TEST(BlackboxToolbarLayoutTest, ActiveDownloadsStayReachable) {
  // A download in flight keeps its button until the very last legal width.
  const auto hidden = SlotsHiddenAtWidth(kOmniboxMinWidthPx + 120, false, true);
  bool downloads_hidden = false;
  for (const auto h : hidden) {
    if (h == BlackboxToolbarSlot::kDownloads) {
      downloads_hidden = true;
    }
  }
  EXPECT_FALSE(downloads_hidden);
}

}  // namespace blackbox
