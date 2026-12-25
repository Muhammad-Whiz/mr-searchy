// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_window_controls.h"

namespace blackbox {

namespace {

constexpr int kOpaqueRadius = 10;
constexpr int kSubtleRadius = 12;
constexpr int kClearRadius = 14;

}  // namespace

BlackboxWindowControlSpec ResolveWindowControlSpec(BlackboxWindowButton button,
                                             BlackboxGlassLevel level) {
  // One geometry for all three buttons; the parameter keeps the call sites
  // explicit so an asymmetric frame has a single place to diverge.
  BlackboxWindowControlSpec spec;
  switch (level) {
    case BlackboxGlassLevel::kOpaque:
      spec.corner_radius_px = kOpaqueRadius;
      break;
    case BlackboxGlassLevel::kSubtleGlass:
      spec.corner_radius_px = kSubtleRadius;
      break;
    case BlackboxGlassLevel::kClearGlass:
      spec.corner_radius_px = kClearRadius;
      break;
  }
  // Clamps that no mode may violate: the hit target floor is an
  // accessibility requirement, not a style preference.
  spec.hit_width_px = (spec.hit_width_px < kMinWindowHitTargetPx)
                          ? kMinWindowHitTargetPx
                          : spec.hit_width_px;
  spec.hit_height_px = (spec.hit_height_px < kMinWindowHitTargetPx)
                           ? kMinWindowHitTargetPx
                           : spec.hit_height_px;
  return spec;
}

BlackboxWindowVisualState ToggleMaximize(BlackboxWindowVisualState current) {
  switch (current) {
    case BlackboxWindowVisualState::kNormal:
    case BlackboxWindowVisualState::kMinimized:
      return BlackboxWindowVisualState::kMaximized;
    case BlackboxWindowVisualState::kMaximized:
      return BlackboxWindowVisualState::kNormal;
    case BlackboxWindowVisualState::kFullscreen:
      // From fullscreen the middle button leaves fullscreen first; a second
      // press then restores normal geometry.
      return BlackboxWindowVisualState::kNormal;
  }
  return BlackboxWindowVisualState::kNormal;
}

BlackboxWindowVisualState TitleBarDoubleClick(BlackboxWindowVisualState current) {
  return ToggleMaximize(current);
}

BlackboxCloseAction DecideWindowClose(const BlackboxWindowStateSnapshot& snapshot) {
  const bool downloads = snapshot.downloads_in_flight;
  const bool forms_at_risk =
      snapshot.open_tab_count > 1 && snapshot.tabs_with_form_input > 0;
  // A single tab with form input loses nothing: the "leave site?" dialog of
  // the page itself already covers it. Escalate only where product-level
  // state would be destroyed without warning.
  if (downloads || forms_at_risk) {
    return BlackboxCloseAction::kAskUser;
  }
  return BlackboxCloseAction::kCloseNow;
}

bool FullscreenExitHintRequired(BlackboxWindowVisualState state) {
  return state == BlackboxWindowVisualState::kFullscreen;
}

}  // namespace blackbox
