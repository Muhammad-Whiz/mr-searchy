// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox toolbar layout — the single solver for the browser toolbar's
// geometry and, with it, the product's VISUAL HIERARCHY contract. The views
// layer (M1 wiring, roadmap task 1.5/1.6) asks this module for exact
// rectangles; it never invents its own spacing.
//
// The hierarchy contract, in measurable form (asserted by the unit tests):
//   1. The omnibox is the dominant element. At any window width >= 960 px it
//      owns >= 40% of the toolbar's inner width; below that the ratio may
//      fall only as far as its 280 px hard minimum allows.
//   2. Navigation (back/forward/reload) is secondary: fixed 40 px controls,
//      never scaled with window width.
//   3. Tertiary actions (bookmark star, downloads, menu) collapse in a fixed
//      order as width shrinks — deterministic, so muscle memory survives.
//   4. Spacing follows the 4/8/12/16/24 scale; nothing else is legal.
//   5. Focus order (keyboard) is fixed: omnibox first, then back, forward,
//      reload, then tertiary left-to-right — the omnibox is where a new
//      window's keyboard focus lands (Chromium convention).
//   6. Glass level changes surface treatment only, never geometry: a layout
//      must not reflow when the user switches themes.

#ifndef CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_TOOLBAR_LAYOUT_H_
#define CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_TOOLBAR_LAYOUT_H_

#include <stdint.h>

#include <vector>

#include "chrome/browser/blackbox/ui/blackbox_theme_engine.h"

namespace blackbox {

// ---- constants (the legal spacing scale and control sizes) ----------------

constexpr int kToolbarHeightPx = 48;
constexpr int kToolbarHeightDensePx = 44;
constexpr int kNavButtonPx = 40;      // back / forward / reload hit target
constexpr int kTertiaryButtonPx = 36; // star / downloads / menu
constexpr int kIconPx = 18;
constexpr int kOmniboxMinWidthPx = 280;
constexpr int kMinWindowWidthPx = 400;   // below this the toolbar cannot lay out
constexpr int kHierarchyFullWidthPx = 960;   // >= this: omnibox owns >= 40%
constexpr double kOmniboxHierarchyShare = 0.40;

// Ordered spacing scale — every gap in the toolbar must be one of these.
constexpr int kSpacingScale[5] = {4, 8, 12, 16, 24};

// Tertiary buttons in collapse order: when the window narrows, these
// disappear exactly in this sequence (star first, menu last — the menu is
// the last control that may never be hidden).
enum class BlackboxToolbarSlot {
  kBack,
  kForward,
  kReload,
  kBookmarkStar,
  kDownloads,
  kMenu,
  kOmnibox,
};

// ---- the solver -----------------------------------------------------------

struct BlackboxToolbarRequest {
  int window_width_px = 1280;
  BlackboxGlassLevel glass = BlackboxGlassLevel::kSubtleGlass;
  bool dense_mode = false;         // compact toolbar (48 -> 44)
  bool downloads_active = false;   // download button visible when true
  bool bookmark_star_visible = true;
};

struct BlackboxToolbarRect {
  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;
};

struct BlackboxToolbarLayout {
  BlackboxToolbarRect back;
  BlackboxToolbarRect forward;
  BlackboxToolbarRect reload;
  BlackboxToolbarRect bookmark_star;
  BlackboxToolbarRect downloads;
  BlackboxToolbarRect menu;
  BlackboxToolbarRect omnibox;

  int toolbar_height = kToolbarHeightPx;
  int window_width = 0;
  double omnibox_share = 0.0;        // omnibox width / inner width
  std::vector<BlackboxToolbarSlot> hidden_slots;   // collapsed by overflow policy
  bool omnibox_focused_expanded = false;     // widened share on focus
};

// Slot visibility for a given width: the collapse decision the solver applies.
std::vector<BlackboxToolbarSlot> SlotsHiddenAtWidth(int window_width_px,
                                              bool bookmark_star_visible,
                                              bool downloads_active);

// Full layout solve. Deterministic for identical inputs.
BlackboxToolbarLayout SolveToolbarLayout(const BlackboxToolbarRequest& request);

// The share the omnibox would own when focused (promotion is capped by the
// same hard minimum of the tertiary buttons; the menu never collapses).
double OmniboxFocusedShare(int window_width_px);

// Keyboard focus order across the toolbar (left-to-right within a tier).
std::vector<BlackboxToolbarSlot> ToolbarFocusOrder();

// Validates that `gap` is on the legal spacing scale; used by the views layer
// in debug builds and by the unit tests.
bool IsLegalSpacing(int gap);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_TOOLBAR_LAYOUT_H_
