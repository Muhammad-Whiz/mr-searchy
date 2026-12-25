// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_menu_model.h"

#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

namespace blackbox {

TEST(BlackboxMenuTest, MenuContainsExactlyTheM1Commands) {
  const auto items = BuildAppMenu(BlackboxMenuContext{});
  ASSERT_EQ(items.size(), 11u);
  // Exactly one entry per M1 command, in section order — no duplicates, no
  // placeholders for features that do not exist yet.
  const BlackboxMenuCommand expected[] = {
      BlackboxMenuCommand::kNewTab,        BlackboxMenuCommand::kNewWindow,
      BlackboxMenuCommand::kCloseTab,      BlackboxMenuCommand::kFind,
      BlackboxMenuCommand::kZoomIn,        BlackboxMenuCommand::kZoomOut,
      BlackboxMenuCommand::kZoomReset,     BlackboxMenuCommand::kBookmarkThisTab,
      BlackboxMenuCommand::kOpenDownloads, BlackboxMenuCommand::kOpenSettings,
      BlackboxMenuCommand::kQuit,
  };
  for (size_t i = 0; i < items.size(); ++i) {
    EXPECT_EQ(items[i].command, expected[i]) << "index " << i;
    EXPECT_FALSE(items[i].label.empty()) << "index " << i;
  }
  EXPECT_EQ(items[0].section, BlackboxMenuSection::kSession);
  EXPECT_EQ(items[3].section, BlackboxMenuSection::kPage);
  EXPECT_EQ(items[8].section, BlackboxMenuSection::kSystem);
}

TEST(BlackboxMenuTest, EveryShortcutIsRegisteredExactlyOnce) {
  const auto items = BuildAppMenu(BlackboxMenuContext{});
  EXPECT_TRUE(ShortcutsAreConflictFree(items));
}

TEST(BlackboxMenuTest, ZoomPolicyFollowsChromiumStepTable) {
  EXPECT_DOUBLE_EQ(NextZoomIn(100.0), 110.0);
  EXPECT_DOUBLE_EQ(NextZoomIn(90.0), 100.0);
  EXPECT_DOUBLE_EQ(NextZoomOut(100.0), 90.0);
  EXPECT_DOUBLE_EQ(NextZoomIn(300.0), 300.0);  // capped at table top
  EXPECT_DOUBLE_EQ(NextZoomOut(25.0), 25.0);   // floored at table bottom
  EXPECT_TRUE(IsZoomReset(100.0));
  EXPECT_FALSE(IsZoomReset(110.0));
  EXPECT_FALSE(IsZoomReset(120.0));  // off-table values are not "reset"
}

TEST(BlackboxMenuTest, ZoomCommandsDisableAtBounds) {
  BlackboxMenuContext ctx;
  ctx.zoom_percent = 300.0;
  auto items = BuildAppMenu(ctx);
  for (const auto& i : items) {
    if (i.command == BlackboxMenuCommand::kZoomIn) {
      EXPECT_FALSE(i.enabled);
    }
  }
  ctx.zoom_percent = 25.0;
  items = BuildAppMenu(ctx);
  for (const auto& i : items) {
    if (i.command == BlackboxMenuCommand::kZoomOut) {
      EXPECT_FALSE(i.enabled);
    }
    if (i.command == BlackboxMenuCommand::kZoomReset) {
      EXPECT_TRUE(i.enabled);
    }
  }
}

TEST(BlackboxMenuTest, ResetZoomDisabledWhenAlready100) {
  BlackboxMenuContext ctx;
  ctx.zoom_percent = 100.0;
  const auto items = BuildAppMenu(ctx);
  for (const auto& i : items) {
    if (i.command == BlackboxMenuCommand::kZoomReset) {
      EXPECT_FALSE(i.enabled);
    }
  }
}

TEST(BlackboxMenuTest, BookmarkItemReflectsActiveTabState) {
  BlackboxMenuContext ctx;
  const auto not_bookmarked = BuildAppMenu(ctx);
  EXPECT_EQ(not_bookmarked[7].label, "Bookmark this tab");
  ctx.bookmarked = true;
  const auto bookmarked = BuildAppMenu(ctx);
  EXPECT_EQ(bookmarked[7].label, "Remove bookmark");
}

TEST(BlackboxMenuTest, DownloadsBadgeOnlyWhenTransfersActive) {
  BlackboxMenuContext ctx;
  const auto idle = BuildAppMenu(ctx);
  EXPECT_EQ(idle[8].label, "Downloads");
  ctx.downloads_active = 2;
  const auto busy = BuildAppMenu(ctx);
  EXPECT_EQ(busy[8].label, "Downloads (in progress)");
}

TEST(BlackboxMenuTest, FindLabelTogglesWithFindBarState) {
  BlackboxMenuContext ctx;
  const auto closed = BuildAppMenu(ctx);
  EXPECT_EQ(closed[3].label, "Find…");
  ctx.find_active = true;
  const auto open = BuildAppMenu(ctx);
  EXPECT_EQ(open[3].label, "Close find bar");
}

}  // namespace blackbox
