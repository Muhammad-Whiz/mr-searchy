// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox theme engine — the single resolution point for every color the
// product UI renders. Phase-1 design system (docs/03-design/design-system.md)
// documents the human-facing spec; this file is the machine source of truth.
//
// Design rules encoded here (enforced by tools/verify/check_themes.py, which
// parses the presets below and computes WCAG ratios — the validator fails the
// build, not a reviewer's eye):
//   * 9 themes: Light (Daylight), Dark (Midnight), Graphite Glass (signature)
//     plus 7 mood themes. Exactly one preset per theme.
//   * Text tokens guarantee >= 4.5:1 (WCAG AA) against background and surface
//     in Opaque mode; glass modes composite a scrim so the *effective*
//     surface keeps the same guarantee on any backdrop.
//   * Status/accent tokens guarantee >= 3:1 (UI component contrast).
//   * Glass levels degrade mechanically, never cosmetically broken: no GPU or
//     no compositor => Opaque. The UI must stay fully functional when
//     transparency is unavailable (authorization, Phase D).
//
// tools/verify/check_themes.py parses `BlackboxThemePalette` member order from this
// header and the `kPreset<Name>` blocks in blackbox_theme_engine.cc, so: do NOT
// reorder members without updating the validator, and keep the one-line
// `// name: <display name>` comment above each preset block exact.

#ifndef CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_THEME_ENGINE_H_
#define CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_THEME_ENGINE_H_

#include <stdint.h>

#include <optional>

#include "third_party/skia/include/core/SkColor.h"

namespace blackbox {

// The 9 shipped themes. Every theme below is a *complete* palette; there are
// no partial presets and no runtime color guessing.
enum class BlackboxThemeId {
  kGraphiteGlass,   // signature dark glass (product default)
  kDaylight,        // light
  kMidnight,        // dark, neutral
  kNordFrost,       // mood: cool nordic
  kSakuraBloom,     // mood: soft pink light
  kMatchaGarden,    // mood: green light
  kAmberDusk,       // mood: warm sunset dark
  kOceanDeep,       // mood: deep blue dark
  kSolarFlare,      // mood: vivid warm light
};

// Translucency levels. Every level must keep the UI usable if the GPU or the
// compositor cannot deliver it — ResolveGlassLevel() downgrades mechanically.
enum class BlackboxGlassLevel {
  kOpaque,       // alpha 255 everywhere, blur 0 — always available
  kSubtleGlass,  // restrained translucency (Graphite Glass default look)
  kClearGlass,   // maximum permitted translucency
};

// Rendering capability of the current window, reported by the views layer.
enum class BlackboxGlassCapability {
  kFull,       // GPU acceleration + compositor: all levels render as specified
  kBasic,      // compositor available, heavy blur unavailable -> Clear falls to Subtle
  kNone,       // no compositor / software-only, blur unavailable -> force Opaque
};

// The complete color set for one theme. Field ORDER is parsed by
// tools/verify/check_themes.py — keep in sync with the validator.
struct BlackboxThemePalette {
  SkColor background;              // window chrome base
  SkColor surface;                 // toolbars, panels, tab strip
  SkColor surface_elevated;        // menus, popups, omnibox dropdown
  SkColor text_primary;
  SkColor text_secondary;
  SkColor accent;                  // focus, active tab underline, omnibox caret
  SkColor accent_secondary;        // gradients, selection, secondary highlights
  SkColor success;
  SkColor warning;
  SkColor danger;
  SkColor tab_active_background;   // active tab pill
  SkColor divider;
};

// Blur/alpha parameters for one glass level (theme-independent by design:
// translucency is a user preference; palettes stay per-theme).
struct BlackboxGlassParams {
  uint8_t window_alpha;    // applied to the window chrome background
  uint8_t surface_alpha;   // applied to toolbar / tab strip panels
  int blur_radius_px;      // 0 when opaque
  int scrim_alpha;         // composited under text-bearing surfaces
};

// Display name used by the settings UI and diagnostics. Strings only here;
// localized display happens in the strings layer (M2).
const char* BlackboxThemeDisplayName(BlackboxThemeId id);
int BlackboxThemeCount();                      // == 9, asserted by the validator
BlackboxThemeId BlackboxThemeDefault();              // kGraphiteGlass
BlackboxGlassLevel BlackboxGlassDefault();           // kSubtleGlass
bool BlackboxThemeIsDark(BlackboxThemeId id);

// Opaque palette for a theme. Pure, total: defined for all 9 ids.
BlackboxThemePalette ResolveThemeOpaque(BlackboxThemeId id);

// Scrim parameters for (theme, level). Scrim keeps text contrast on glass:
// dark themes scrim toward black, light themes toward white.
BlackboxGlassParams ResolveGlassParams(BlackboxThemeId id, BlackboxGlassLevel level);

// Mechanical, capability-aware downgrade (never user-visible as an error):
//   kFull  -> request passes through
//   kBasic -> kClearGlass degrades to kSubtleGlass, else passes through
//   kNone  -> everything degrades to kOpaque
BlackboxGlassLevel ResolveGlassLevel(BlackboxGlassLevel requested, BlackboxGlassCapability cap);

// Final palette the UI paints with. Guarantees: every text token meets AA
// against background AND against the *effective* (scrim-composited) surface;
// status tokens meet 3:1; the accent is the user's override when given.
BlackboxThemePalette ResolveTheme(BlackboxThemeId id,
                            BlackboxGlassLevel level,
                            BlackboxGlassCapability cap,
                            std::optional<SkColor> accent_override = std::nullopt);

// Effective surface color actually rendered at `level` (palette surface
// composited with the theme's scrim). The unit tests assert AA contrast
// against this value for every (theme, level) pair.
SkColor EffectiveSurface(const BlackboxThemePalette& opaque, BlackboxGlassLevel level);

// Applies an accent override: replaces `accent` only (accent_secondary stays
// theme-authored so gradients remain designed, not accidental).
BlackboxThemePalette ApplyAccentOverride(const BlackboxThemePalette& base,
                                   std::optional<SkColor> accent_override);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_UI_BLACKBOX_THEME_ENGINE_H_
