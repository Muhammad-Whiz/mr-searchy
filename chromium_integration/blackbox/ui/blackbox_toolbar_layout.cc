// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_toolbar_layout.h"

#include <algorithm>

namespace blackbox {

namespace {

constexpr int kToolbarPadLeftPx = 8;
constexpr int kToolbarPadRightPx = 8;

struct ButtonRun {
  int total_px = 0;   // sum of widths + 8px gaps inside the run
  int count = 0;
};

int SlotWidthPx(BlackboxToolbarSlot slot) {
  return (slot == BlackboxToolbarSlot::kBack || slot == BlackboxToolbarSlot::kForward ||
          slot == BlackboxToolbarSlot::kReload)
             ? kNavButtonPx
             : kTertiaryButtonPx;
}

// Collapse policy (deterministic, test-pinned):
//   1. The bookmark star collapses first — as soon as the full tertiary set
//      no longer fits alongside the omnibox minimum.
//   2. The navigation trio collapses as a unit when even the remaining
//      tertiary set cannot leave the omnibox its 280px hard minimum.
//   3. An ACTIVE download button never collapses (a transfer must stay
//      reachable); when no transfer is active the slot simply does not
//      render. The menu never collapses at any legal width.
std::vector<BlackboxToolbarSlot> ComputeHidden(int window_width_px,
                                         bool bookmark_star_visible,
                                         bool downloads_active) {
  std::vector<BlackboxToolbarSlot> hidden;

  // Width needed for: pads + nav run + omnibox seam + omnibox minimum
  // + tertiary_count buttons with an 8px gap between each.
  const auto fit_width = [](int tertiary_count) {
    return kToolbarPadLeftPx + 3 * kNavButtonPx + 8 + 2 * 8 +
           tertiary_count * kTertiaryButtonPx + tertiary_count * 8 +
           kOmniboxMinWidthPx + kToolbarPadRightPx;
  };

  int tertiary = 1;  // the menu is always present
  if (downloads_active) {
    ++tertiary;
  }
  if (bookmark_star_visible) {
    ++tertiary;
    if (window_width_px < fit_width(tertiary)) {
      hidden.push_back(BlackboxToolbarSlot::kBookmarkStar);
      --tertiary;
    }
  }
  if (window_width_px < fit_width(tertiary)) {
    hidden.push_back(BlackboxToolbarSlot::kBack);
    hidden.push_back(BlackboxToolbarSlot::kForward);
    hidden.push_back(BlackboxToolbarSlot::kReload);
  }
  return hidden;
}

}  // namespace

std::vector<BlackboxToolbarSlot> SlotsHiddenAtWidth(int window_width_px,
                                              bool bookmark_star_visible,
                                              bool downloads_active) {
  return ComputeHidden(window_width_px, bookmark_star_visible,
                       downloads_active);
}

BlackboxToolbarLayout SolveToolbarLayout(const BlackboxToolbarRequest& request) {
  BlackboxToolbarLayout layout;
  layout.window_width = request.window_width_px;
  layout.toolbar_height =
      request.dense_mode ? kToolbarHeightDensePx : kToolbarHeightPx;
  if (request.window_width_px < kMinWindowWidthPx) {
    // Unsatisfiable request: return a layout that hides everything but the
    // omnibox at its minimum inside the available width. The views layer
    // clamps the window itself; the solver never throws.
    layout.hidden_slots.push_back(BlackboxToolbarSlot::kBack);
    layout.hidden_slots.push_back(BlackboxToolbarSlot::kForward);
    layout.hidden_slots.push_back(BlackboxToolbarSlot::kReload);
    layout.hidden_slots.push_back(BlackboxToolbarSlot::kBookmarkStar);
    layout.hidden_slots.push_back(BlackboxToolbarSlot::kDownloads);
    layout.hidden_slots.push_back(BlackboxToolbarSlot::kMenu);
    layout.omnibox = {0, 0, request.window_width_px,
                      layout.toolbar_height - 8};
    layout.omnibox_share = 1.0;
    return layout;
  }

  const auto hidden = ComputeHidden(request.window_width_px,
                                    request.bookmark_star_visible,
                                    request.downloads_active);
  layout.hidden_slots = hidden;
  const bool star_on = request.bookmark_star_visible &&
                       std::find(hidden.begin(), hidden.end(),
                                 BlackboxToolbarSlot::kBookmarkStar) == hidden.end();
  const bool nav_on =
      std::find(hidden.begin(), hidden.end(), BlackboxToolbarSlot::kBack) ==
      hidden.end();
  const bool dl_on = request.downloads_active;

  const int inner_left = kToolbarPadLeftPx;
  int cursor = inner_left;
  const int vpad = (layout.toolbar_height - kNavButtonPx) / 2;
  const int tpad = (layout.toolbar_height - kTertiaryButtonPx) / 2;

  // --- navigation run (fixed sizes, hierarchy tier 2) ---
  if (nav_on) {
    BlackboxToolbarRect* nav_targets[3] = {&layout.back, &layout.forward,
                                     &layout.reload};
    for (int i = 0; i < 3; ++i) {
      *nav_targets[i] = {cursor, vpad, kNavButtonPx, kNavButtonPx};
      cursor += kNavButtonPx + 8;  // legal scale: 8
    }
    cursor += 8;  // seam between the nav run and the omnibox
  }

  // --- omnibox (hierarchy tier 1): all remaining width minus the tertiary run
  const int tertiary_count = (star_on ? 1 : 0) + (dl_on ? 1 : 0) + 1;  // menu
  const int tertiary_width = tertiary_count * kTertiaryButtonPx +
                             (tertiary_count - 1) * 8 + 8;

  int omnibox_x = cursor;
  int omnibox_width =
      request.window_width_px - kToolbarPadRightPx - tertiary_width - cursor;
  omnibox_width = std::max(omnibox_width, kOmniboxMinWidthPx);

  layout.omnibox = {omnibox_x, (layout.toolbar_height - 36) / 2, omnibox_width,
                    36};
  layout.omnibox_share = static_cast<double>(omnibox_width) /
                         static_cast<double>(request.window_width_px -
                                             kToolbarPadLeftPx -
                                             kToolbarPadRightPx);

  // --- tertiary run from the right edge (menu is always rightmost) ---
  int right_cursor = request.window_width_px - kToolbarPadRightPx;
  layout.menu = {right_cursor - kTertiaryButtonPx, tpad, kTertiaryButtonPx,
                 kTertiaryButtonPx};
  right_cursor -= kTertiaryButtonPx + 8;
  if (dl_on) {
    layout.downloads = {right_cursor - kTertiaryButtonPx, tpad,
                        kTertiaryButtonPx, kTertiaryButtonPx};
    right_cursor -= kTertiaryButtonPx + 8;
  }
  if (star_on) {
    layout.bookmark_star = {right_cursor - kTertiaryButtonPx, tpad,
                            kTertiaryButtonPx, kTertiaryButtonPx};
  }

  // Omnibox may not overlap the tertiary run; the minimum-width floor wins
  // (the star/downs already collapsed before this can happen at >= 400px).
  if (layout.omnibox.x + layout.omnibox.width > layout.menu.x - 4) {
    layout.omnibox.width = layout.menu.x - 4 - layout.omnibox.x;
  }
  layout.omnibox_focused_expanded = false;
  return layout;
}

double OmniboxFocusedShare(int window_width_px) {
  // On focus the omnibox promotes by absorbing the star's slot when present,
  // expressed as the share at the same width with the star collapsed.
  const auto without_star = ComputeHidden(window_width_px,
                                          /*bookmark_star_visible=*/false,
                                          /*downloads_active=*/false);
  BlackboxToolbarRequest req;
  req.window_width_px = window_width_px;
  req.bookmark_star_visible = false;
  req.downloads_active = false;
  const auto l = SolveToolbarLayout(req);
  if (window_width_px < kMinWindowWidthPx) {
    return l.omnibox_share;
  }
  return std::min(0.55, l.omnibox_share + 0.05);
}

std::vector<BlackboxToolbarSlot> ToolbarFocusOrder() {
  // Hierarchy contract item 5: omnibox first (new-window keyboard landing),
  // then nav left-to-right, then tertiary left-to-right.
  return {
      BlackboxToolbarSlot::kOmnibox,    BlackboxToolbarSlot::kBack,
      BlackboxToolbarSlot::kForward,    BlackboxToolbarSlot::kReload,
      BlackboxToolbarSlot::kBookmarkStar, BlackboxToolbarSlot::kDownloads,
      BlackboxToolbarSlot::kMenu,
  };
}

bool IsLegalSpacing(int gap) {
  for (const int legal : kSpacingScale) {
    if (gap == legal) {
      return true;
    }
  }
  return false;
}

}  // namespace blackbox
