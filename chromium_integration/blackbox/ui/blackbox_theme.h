// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Graphite Glass design tokens — C++ side. Values are the single source of
// truth for product UI in the browser process; the Phase-1 design system
// (docs/03-design/design-system.md) documents the human-facing spec and the
// two must agree. Dark/light resolution only in Milestone 0; opacity and blur
// arrive with the theme engine (Milestone 4).

#ifndef CHROME_BROWSER_BLACKBOX_UI_BB_BLACKBOX_THEME_H_
#define CHROME_BROWSER_BLACKBOX_UI_BB_BLACKBOX_THEME_H_

#include "third_party/skia/include/core/SkColor.h"

namespace blackbox {

enum class ThemeToken {
  kObsidianBackground,       // deepest chrome surface
  kGraphiteSurface,          // panels, toolbars
  kSoftWhiteText,            // primary text
  kTitaniumSilverSecondary,  // secondary text, dividers
  kElectricBlueAccent,       // primary accent / focus
  kVioletAccentSecondary,    // AI surfaces, gradients
  kEmeraldSuccess,           // success / shield-secure states
};

// Resolves a design token for the requested color scheme.
// `dark` follows the active browser color scheme.
SkColor ResolveThemeToken(ThemeToken token, bool dark);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_UI_BB_BLACKBOX_THEME_H_
