// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_window_controls.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace blackbox {

TEST(BlackboxWindowControlsTest, HitTargetsNeverFallBelowAccessibilityFloor) {
  for (int l = 0; l <= static_cast<int>(BlackboxGlassLevel::kClearGlass); ++l) {
    const BlackboxGlassLevel level = static_cast<BlackboxGlassLevel>(l);
    for (int b = 0; b <= static_cast<int>(BlackboxWindowButton::kClose); ++b) {
      const BlackboxWindowControlSpec spec = ResolveWindowControlSpec(
          static_cast<BlackboxWindowButton>(b), level);
      EXPECT_GE(spec.hit_width_px, kMinWindowHitTargetPx) << "level " << l;
      EXPECT_GE(spec.hit_height_px, kMinWindowHitTargetPx) << "level " << l;
    }
  }
}

TEST(BlackboxWindowControlsTest, ControlsAreQuieterThanToolbarButtons) {
  // Visual hierarchy: window controls (36px) are strictly smaller than the
  // toolbar's primary buttons (40px) so the omnibox tier dominates.
  const BlackboxWindowControlSpec close =
      ResolveWindowControlSpec(BlackboxWindowButton::kClose, BlackboxGlassLevel::kSubtleGlass);
  EXPECT_LT(close.hit_width_px, 40);
  EXPECT_LT(close.icon_px, 18);
}

TEST(BlackboxWindowControlsTest, GlassLevelChangesRadiusOnly) {
  const BlackboxWindowControlSpec opaque = ResolveWindowControlSpec(
      BlackboxWindowButton::kMaximizeRestore, BlackboxGlassLevel::kOpaque);
  const BlackboxWindowControlSpec clear = ResolveWindowControlSpec(
      BlackboxWindowButton::kMaximizeRestore, BlackboxGlassLevel::kClearGlass);
  EXPECT_EQ(opaque.hit_width_px, clear.hit_width_px);
  EXPECT_EQ(opaque.hit_height_px, clear.hit_height_px);
  EXPECT_LT(opaque.corner_radius_px, clear.corner_radius_px);
}

TEST(BlackboxWindowControlsTest, MaximizeToggleStateMachine) {
  EXPECT_EQ(ToggleMaximize(BlackboxWindowVisualState::kNormal),
            BlackboxWindowVisualState::kMaximized);
  EXPECT_EQ(ToggleMaximize(BlackboxWindowVisualState::kMaximized),
            BlackboxWindowVisualState::kNormal);
  EXPECT_EQ(ToggleMaximize(BlackboxWindowVisualState::kMinimized),
            BlackboxWindowVisualState::kMaximized);
  // Fullscreen exits fullscreen first; no double-maximize surprise.
  EXPECT_EQ(ToggleMaximize(BlackboxWindowVisualState::kFullscreen),
            BlackboxWindowVisualState::kNormal);
  EXPECT_EQ(TitleBarDoubleClick(BlackboxWindowVisualState::kNormal),
            BlackboxWindowVisualState::kMaximized);
}

TEST(BlackboxWindowControlsTest, CloseEscalatesOnlyWhenStateWouldBeDestroyed) {
  BlackboxWindowStateSnapshot snap;
  snap.open_tab_count = 1;
  EXPECT_EQ(DecideWindowClose(snap), BlackboxCloseAction::kCloseNow);

  snap.downloads_in_flight = true;
  EXPECT_EQ(DecideWindowClose(snap), BlackboxCloseAction::kAskUser);

  snap.downloads_in_flight = false;
  snap.open_tab_count = 3;
  snap.tabs_with_form_input = 1;
  EXPECT_EQ(DecideWindowClose(snap), BlackboxCloseAction::kAskUser);

  // A single tab with form input is covered by the page's own leave dialog.
  snap.open_tab_count = 1;
  EXPECT_EQ(DecideWindowClose(snap), BlackboxCloseAction::kCloseNow);
}

TEST(BlackboxWindowControlsTest, FullscreenExitHintIsMandatory) {
  EXPECT_FALSE(FullscreenExitHintRequired(BlackboxWindowVisualState::kNormal));
  EXPECT_TRUE(FullscreenExitHintRequired(BlackboxWindowVisualState::kFullscreen));
}

}  // namespace blackbox
