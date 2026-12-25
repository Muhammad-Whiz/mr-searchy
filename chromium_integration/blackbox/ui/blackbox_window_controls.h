// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox window controls — geometry and behavior policy for the custom
// (Graphite Glass) window frame on Linux. The real buttons are drawn by the
// Chromium views layer during M1 wiring (roadmap task 1.4/1.6); every
// measurement, state transition and close-decision they consume comes from
// here so the frame behaves identically across all 9 themes and 3 glass
// levels and stays fully testable without a live window.
//
// Visual-hierarchy contract (Phase D): window controls are the QUIETEST
// element of the chrome. Their hit targets are deliberately smaller than
// toolbar buttons (36px vs 40px), sit on the far right, and their glyph is
// 1px thinner than toolbar icons. Glass mode shrinks the corner radius with
// the surface, never with the hit target — small hit targets are an
// accessibility regression and are rejected by the unit tests.

#ifndef CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_WINDOW_CONTROLS_H_
#define CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_WINDOW_CONTROLS_H_

#include <stdint.h>

#include "chrome/browser/blackbox/ui/blackbox_theme_engine.h"

namespace blackbox {

// The three buttons of the custom Linux frame. Order is fixed (minimize,
// maximize/restore, close) — mirroring the GNOME/Adwaita arrangement the
// product ships by default; a per-OS reversal remains a platform decision
// for M2, not a theme decision.
enum class BlackboxWindowButton {
  kMinimize,
  kMaximizeRestore,
  kClose,
};

// Geometry for one button. `hit` is the interactive box; `icon` is the drawn
// glyph inside it. Hit targets never shrink below 32px in any mode.
struct BlackboxWindowControlSpec {
  int hit_width_px = 36;
  int hit_height_px = 36;
  int icon_px = 14;
  int corner_radius_px = 18;  // pill buttons; shrinks with the glass surface
  int spacing_px = 4;         // gap between adjacent buttons
};

// Resolved geometry for one button at a given glass level. All buttons share
// geometry by design; `button` is accepted so a future asymmetric frame
// (e.g. a wider restore button) still has exactly one resolution point.
BlackboxWindowControlSpec ResolveWindowControlSpec(BlackboxWindowButton button,
                                             BlackboxGlassLevel level);

// Hit-target invariant used by the unit tests and by the frame view.
constexpr int kMinWindowHitTargetPx = 32;

// Visual state machine of the custom frame window.
enum class BlackboxWindowVisualState {
  kNormal,
  kMaximized,
  kMinimized,
  kFullscreen,
};

// Toggle semantics of the middle button. From fullscreen the middle button
// restores the pre-fullscreen geometry (Chromium's own behavior), it does
// not double-maximize.
BlackboxWindowVisualState ToggleMaximize(BlackboxWindowVisualState current);

// Title-bar double-click follows the same mapping as the middle button.
BlackboxWindowVisualState TitleBarDoubleClick(BlackboxWindowVisualState current);

// Close decision for the whole window. The product never silently destroys
// state: an in-flight download, or more than one tab with uncommitted form
// input, escalates to a confirmation instead of a close.
struct BlackboxWindowStateSnapshot {
  int open_tab_count = 1;          // >= 1
  bool downloads_in_flight = false;
  int tabs_with_form_input = 0;    // uncommitted editable-form tabs
};

enum class BlackboxCloseAction {
  kCloseNow,        // destroy the window immediately
  kAskUser,         // show the "close anyway?" confirmation
};

BlackboxCloseAction DecideWindowClose(const BlackboxWindowStateSnapshot& snapshot);

// Fullscreen exit hint: Chromium keeps a small "leave fullscreen" affordance.
// The frame exposes whether that hint must be shown (it must, always, so a
// user can never feel trapped — no theme can disable it).
bool FullscreenExitHintRequired(BlackboxWindowVisualState state);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_WINDOW_CONTROLS_H_
