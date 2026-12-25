// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox motion system — every animation the product runs resolves a
// token here first, so durations, curves and degradation policy live in one
// auditable place instead of scattered across views code.
//
// Product rules encoded (authorization, Phase D):
//   * responsiveness beats decoration: UI-interactive tokens stay under
//     250 ms so controls never feel heavy;
//   * prefers-reduced-motion collapses every token to an instant cut (the
//     content change still happens; only the in-between disappears);
//   * when GPU acceleration is unavailable, blur/parallax-style tokens
//     degrade to crossfade — layout stays valid, effects become cheap.

#ifndef CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_MOTION_H_
#define CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_MOTION_H_

#include <stdint.h>

namespace blackbox {

enum class BlackboxMotionToken {
  kInstant,        // cut: tab switch content swap, theme switch
  kFast,           // hover states, control feedback
  kStandard,       // menu open/close, dropdown, tooltip
  kEmphasized,     // window state transitions, first-run reveals
  kTabRipple,      // active-tab selection indicator slide
  kPanelReveal,    // downloads bubble, settings sheet (blur-capable)
  kLoadingPulse,   // loading indicator pulse
  kThemeTransition,// crossfade when switching themes
};

enum class BlackboxMotionCurve {
  kLinear,
  kStandard,     // cubic-bezier(0.2, 0, 0, 1): accelerate then settle
  kDecelerate,   // cubic-bezier(0, 0, 0, 1): fast in, gentle out
  kEmphasized,   // cubic-bezier(0.2, 0, 0, 1) with slight overshoot in views
};

// Capability/permission flags fed in by the views layer per window.
enum BlackboxMotionFlag : uint32_t {
  kMotionFlagNone = 0,
  // The OS/user requested reduced motion (prefers-reduced-motion).
  kMotionReduced = 1 << 0,
  // No GPU acceleration available for this window (software compositing).
  kMotionNoGpu = 1 << 1,
};

struct BlackboxMotionSpec {
  int duration_ms;
  BlackboxMotionCurve curve;
  // True when the token must render as an instant cut for this window.
  bool is_instant_cut;
  // True when the token is blur/parallax-class and must degrade to
  // crossfade when no GPU is available.
  bool degrades_without_gpu;
};

// Resolve one token for one window state. Total and deterministic.
BlackboxMotionSpec ResolveMotion(BlackboxMotionToken token, uint32_t flags);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_MOTION_H_
