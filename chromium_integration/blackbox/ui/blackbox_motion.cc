// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_motion.h"

namespace blackbox {

BlackboxMotionSpec ResolveMotion(BlackboxMotionToken token, uint32_t flags) {
  const bool reduced = (flags & kMotionReduced) != 0;
  const bool no_gpu = (flags & kMotionNoGpu) != 0;

  // Base spec table. Interactive durations are deliberately short (see
  // header rules); emphasized/panel tokens carry the "premium" feel without
  // ever blocking input for long.
  BlackboxMotionSpec spec;
  spec.is_instant_cut = false;
  spec.degrades_without_gpu = false;
  switch (token) {
    case BlackboxMotionToken::kInstant:
      spec.duration_ms = 0;
      spec.curve = BlackboxMotionCurve::kLinear;
      spec.is_instant_cut = true;
      break;
    case BlackboxMotionToken::kFast:
      spec.duration_ms = 120;
      spec.curve = BlackboxMotionCurve::kDecelerate;
      break;
    case BlackboxMotionToken::kStandard:
      spec.duration_ms = 180;
      spec.curve = BlackboxMotionCurve::kStandard;
      break;
    case BlackboxMotionToken::kEmphasized:
      spec.duration_ms = 240;
      spec.curve = BlackboxMotionCurve::kEmphasized;
      break;
    case BlackboxMotionToken::kTabRipple:
      spec.duration_ms = 160;
      spec.curve = BlackboxMotionCurve::kDecelerate;
      break;
    case BlackboxMotionToken::kPanelReveal:
      spec.duration_ms = 220;
      spec.curve = BlackboxMotionCurve::kStandard;
      spec.degrades_without_gpu = true;
      break;
    case BlackboxMotionToken::kLoadingPulse:
      spec.duration_ms = 900;
      spec.curve = BlackboxMotionCurve::kLinear;
      break;
    case BlackboxMotionToken::kThemeTransition:
      spec.duration_ms = 180;
      spec.curve = BlackboxMotionCurve::kDecelerate;
      spec.degrades_without_gpu = true;
      break;
    default:
      spec.duration_ms = 180;
      spec.curve = BlackboxMotionCurve::kStandard;
      break;
  }

  if (reduced) {
    // The change itself still happens; the in-between is removed.
    spec.duration_ms = 0;
    spec.is_instant_cut = true;
    spec.degrades_without_gpu = false;
    return spec;
  }
  if (no_gpu && spec.degrades_without_gpu) {
    // Blur/parallax-class effects collapse to a plain crossfade: same
    // duration, cheap curve. Layout never depends on the effect.
    spec.curve = BlackboxMotionCurve::kLinear;
  }
  return spec;
}

}  // namespace blackbox
