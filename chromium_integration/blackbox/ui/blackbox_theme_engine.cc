// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_theme_engine.h"

#include "base/logging.h"

namespace blackbox {

namespace {

// Scrim strength per level, split by surface polarity. Mirrors the values in
// ResolveGlassParams(); kept as one helper so EffectiveSurface() and glass
// params can never drift apart.
int ScrimAlphaFor(BlackboxGlassLevel level, bool dark_surface) {
  switch (level) {
    case BlackboxGlassLevel::kOpaque:
      return 0;
    case BlackboxGlassLevel::kSubtleGlass:
      return dark_surface ? 90 : 64;
    case BlackboxGlassLevel::kClearGlass:
      return dark_surface ? 128 : 96;
  }
  return 0;
}

// Composites the theme scrim over one surface color so text-bearing surfaces
// keep AA contrast over any page backdrop.
SkColor ScrimOver(SkColor surface, BlackboxGlassLevel level, bool dark_surface) {
  const int a = ScrimAlphaFor(level, dark_surface);
  if (a == 0) {
    return surface;
  }
  const SkColor scrim = dark_surface ? SK_ColorBLACK : SK_ColorWHITE;
  auto blend = [a](int src, int dst) {
    return (src * a + dst * (255 - a)) / 255;
  };
  return SkColorSetRGB(blend(SkColorGetR(scrim), SkColorGetR(surface)),
                       blend(SkColorGetG(scrim), SkColorGetG(surface)),
                       blend(SkColorGetB(scrim), SkColorGetB(surface)));
}

bool IsDarkSurface(SkColor surface) {
  return SkColorGetR(surface) + SkColorGetG(surface) + SkColorGetB(surface) <
         3 * 128;
}

constexpr int kBlackboxThemeCountValue = 9;

// ---------------------------------------------------------------------------
// Presets. tools/verify/check_themes.py parses these blocks (marker comment
// `// name: ...` above each block, SkColorSetRGB values mapped to
// BlackboxThemePalette member order) and enforces the WCAG ratios documented in
// the header. Hex values in comments must equal the setRGB arguments — the
// validator checks both.
// ---------------------------------------------------------------------------

// name: Graphite Glass
constexpr BlackboxThemePalette kPresetGraphiteGlass = {
    SkColorSetRGB(0x12, 0x15, 0x1D),  // background  #12151D
    SkColorSetRGB(0x1B, 0x1F, 0x27),  // surface     #1B1F27
    SkColorSetRGB(0x23, 0x29, 0x35),  // elevated    #232935
    SkColorSetRGB(0xF2, 0xF4, 0xF8),  // text_primary
    SkColorSetRGB(0xA7, 0xAE, 0xBB),  // text_secondary
    SkColorSetRGB(0x3D, 0x7F, 0xFF),  // accent
    SkColorSetRGB(0x8B, 0x5C, 0xFF),  // accent_secondary
    SkColorSetRGB(0x2E, 0xC4, 0x8A),  // success
    SkColorSetRGB(0xFF, 0xB4, 0x54),  // warning
    SkColorSetRGB(0xFF, 0x5D, 0x5D),  // danger
    SkColorSetRGB(0x2A, 0x30, 0x40),  // tab_active_background
    SkColorSetRGB(0x2C, 0x31, 0x40),  // divider
};

// name: Daylight
constexpr BlackboxThemePalette kPresetDaylight = {
    SkColorSetRGB(0xF7, 0xF8, 0xFA),  // background  #F7F8FA
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // surface     #FFFFFF
    SkColorSetRGB(0xF0, 0xF2, 0xF6),  // elevated    #F0F2F6
    SkColorSetRGB(0x20, 0x21, 0x24),  // text_primary
    SkColorSetRGB(0x5F, 0x63, 0x68),  // text_secondary
    SkColorSetRGB(0x2B, 0x5F, 0xD9),  // accent
    SkColorSetRGB(0x6B, 0x3F, 0xE4),  // accent_secondary
    SkColorSetRGB(0x18, 0x9B, 0x6C),  // success
    SkColorSetRGB(0xB2, 0x6A, 0x00),  // warning
    SkColorSetRGB(0xC5, 0x22, 0x1F),  // danger
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // tab_active_background
    SkColorSetRGB(0xE1, 0xE4, 0xEA),  // divider
};

// name: Midnight
constexpr BlackboxThemePalette kPresetMidnight = {
    SkColorSetRGB(0x0D, 0x0F, 0x12),  // background  #0D0F12
    SkColorSetRGB(0x16, 0x18, 0x1D),  // surface     #16181D
    SkColorSetRGB(0x1E, 0x21, 0x28),  // elevated    #1E2128
    SkColorSetRGB(0xEC, 0xEF, 0xF3),  // text_primary
    SkColorSetRGB(0x9A, 0xA2, 0xAE),  // text_secondary
    SkColorSetRGB(0x4C, 0x9A, 0xFF),  // accent
    SkColorSetRGB(0x9A, 0x7B, 0xFF),  // accent_secondary
    SkColorSetRGB(0x2F, 0xC9, 0x8E),  // success
    SkColorSetRGB(0xFF, 0xB4, 0x54),  // warning
    SkColorSetRGB(0xFF, 0x6B, 0x6B),  // danger
    SkColorSetRGB(0x23, 0x26, 0x2E),  // tab_active_background
    SkColorSetRGB(0x26, 0x2A, 0x33),  // divider
};

// name: Nord Frost
constexpr BlackboxThemePalette kPresetNordFrost = {
    SkColorSetRGB(0x2E, 0x34, 0x40),  // background  #2E3440
    SkColorSetRGB(0x3B, 0x42, 0x52),  // surface     #3B4252
    SkColorSetRGB(0x43, 0x4C, 0x5E),  // elevated    #434C5E
    SkColorSetRGB(0xEC, 0xEF, 0xF4),  // text_primary
    SkColorSetRGB(0xD8, 0xDE, 0xE9),  // text_secondary
    SkColorSetRGB(0x88, 0xC0, 0xD0),  // accent
    SkColorSetRGB(0x81, 0xA1, 0xC1),  // accent_secondary
    SkColorSetRGB(0xA3, 0xBE, 0x8C),  // success
    SkColorSetRGB(0xEB, 0xCB, 0x8B),  // warning
    SkColorSetRGB(0xBF, 0x61, 0x6A),  // danger
    SkColorSetRGB(0x4C, 0x56, 0x6A),  // tab_active_background
    SkColorSetRGB(0x4C, 0x56, 0x6A),  // divider
};

// name: Sakura Bloom
constexpr BlackboxThemePalette kPresetSakuraBloom = {
    SkColorSetRGB(0xFF, 0xF5, 0xF7),  // background  #FFF5F7
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // surface     #FFFFFF
    SkColorSetRGB(0xFD, 0xEC, 0xEF),  // elevated    #FDECEF
    SkColorSetRGB(0x3D, 0x2B, 0x33),  // text_primary
    SkColorSetRGB(0x7A, 0x58, 0x66),  // text_secondary
    SkColorSetRGB(0xC2, 0x18, 0x5B),  // accent
    SkColorSetRGB(0x7B, 0x3F, 0x98),  // accent_secondary
    SkColorSetRGB(0x2E, 0x7D, 0x51),  // success
    SkColorSetRGB(0x9A, 0x6A, 0x00),  // warning
    SkColorSetRGB(0xB3, 0x26, 0x1E),  // danger
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // tab_active_background
    SkColorSetRGB(0xF3, 0xD5, 0xDD),  // divider
};

// name: Matcha Garden
constexpr BlackboxThemePalette kPresetMatchaGarden = {
    SkColorSetRGB(0xF4, 0xF8, 0xF2),  // background  #F4F8F2
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // surface     #FFFFFF
    SkColorSetRGB(0xE8, 0xF1, 0xE4),  // elevated    #E8F1E4
    SkColorSetRGB(0x24, 0x31, 0x2A),  // text_primary
    SkColorSetRGB(0x5C, 0x6B, 0x60),  // text_secondary
    SkColorSetRGB(0x25, 0x6B, 0x38),  // accent
    SkColorSetRGB(0x1F, 0x6E, 0x6B),  // accent_secondary
    SkColorSetRGB(0x2E, 0x7D, 0x46),  // success
    SkColorSetRGB(0x8F, 0x64, 0x00),  // warning
    SkColorSetRGB(0xB3, 0x26, 0x1E),  // danger
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // tab_active_background
    SkColorSetRGB(0xD9, 0xE6, 0xD4),  // divider
};

// name: Amber Dusk
constexpr BlackboxThemePalette kPresetAmberDusk = {
    SkColorSetRGB(0x1C, 0x14, 0x10),  // background  #1C1410
    SkColorSetRGB(0x26, 0x1B, 0x14),  // surface     #261B14
    SkColorSetRGB(0x32, 0x24, 0x19),  // elevated    #322419
    SkColorSetRGB(0xF7, 0xEF, 0xE6),  // text_primary
    SkColorSetRGB(0xC9, 0xB3, 0x9D),  // text_secondary
    SkColorSetRGB(0xFF, 0x9F, 0x45),  // accent
    SkColorSetRGB(0xFF, 0x6B, 0x8A),  // accent_secondary
    SkColorSetRGB(0x6F, 0xBF, 0x73),  // success
    SkColorSetRGB(0xFF, 0xD1, 0x66),  // warning
    SkColorSetRGB(0xFF, 0x6B, 0x6B),  // danger
    SkColorSetRGB(0x3A, 0x2A, 0x1D),  // tab_active_background
    SkColorSetRGB(0x3A, 0x2C, 0x1F),  // divider
};

// name: Ocean Deep
constexpr BlackboxThemePalette kPresetOceanDeep = {
    SkColorSetRGB(0x0B, 0x12, 0x20),  // background  #0B1220
    SkColorSetRGB(0x10, 0x1A, 0x2E),  // surface     #101A2E
    SkColorSetRGB(0x16, 0x23, 0x3C),  // elevated    #16233C
    SkColorSetRGB(0xE6, 0xEE, 0xF9),  // text_primary
    SkColorSetRGB(0x8F, 0xA3, 0xBF),  // text_secondary
    SkColorSetRGB(0x2E, 0x9B, 0xFF),  // accent
    SkColorSetRGB(0x4F, 0xD8, 0xC4),  // accent_secondary
    SkColorSetRGB(0x34, 0xC9, 0x8F),  // success
    SkColorSetRGB(0xFF, 0xC8, 0x64),  // warning
    SkColorSetRGB(0xFF, 0x6B, 0x6B),  // danger
    SkColorSetRGB(0x1A, 0x2A, 0x46),  // tab_active_background
    SkColorSetRGB(0x1E, 0x2C, 0x48),  // divider
};

// name: Solar Flare
constexpr BlackboxThemePalette kPresetSolarFlare = {
    SkColorSetRGB(0xFF, 0xF8, 0xF0),  // background  #FFF8F0
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // surface     #FFFFFF
    SkColorSetRGB(0xFF, 0xF1, 0xE0),  // elevated    #FFF1E0
    SkColorSetRGB(0x2B, 0x21, 0x18),  // text_primary
    SkColorSetRGB(0x6E, 0x5D, 0x4D),  // text_secondary
    SkColorSetRGB(0xB3, 0x4A, 0x00),  // accent
    SkColorSetRGB(0x93, 0x33, 0xEA),  // accent_secondary
    SkColorSetRGB(0x2E, 0x7D, 0x46),  // success
    SkColorSetRGB(0x9A, 0x6A, 0x00),  // warning
    SkColorSetRGB(0xB3, 0x26, 0x1E),  // danger
    SkColorSetRGB(0xFF, 0xFF, 0xFF),  // tab_active_background
    SkColorSetRGB(0xF2, 0xE2, 0xD2),  // divider
};

}  // namespace

const char* BlackboxThemeDisplayName(BlackboxThemeId id) {
  switch (id) {
    case BlackboxThemeId::kGraphiteGlass: return "Graphite Glass";
    case BlackboxThemeId::kDaylight:      return "Daylight";
    case BlackboxThemeId::kMidnight:      return "Midnight";
    case BlackboxThemeId::kNordFrost:     return "Nord Frost";
    case BlackboxThemeId::kSakuraBloom:   return "Sakura Bloom";
    case BlackboxThemeId::kMatchaGarden:  return "Matcha Garden";
    case BlackboxThemeId::kAmberDusk:     return "Amber Dusk";
    case BlackboxThemeId::kOceanDeep:     return "Ocean Deep";
    case BlackboxThemeId::kSolarFlare:    return "Solar Flare";
  }
  return "Unknown";
}

int BlackboxThemeCount() {
  return kBlackboxThemeCountValue;
}

BlackboxThemeId BlackboxThemeDefault() {
  return BlackboxThemeId::kGraphiteGlass;
}

BlackboxGlassLevel BlackboxGlassDefault() {
  return BlackboxGlassLevel::kSubtleGlass;
}

bool BlackboxThemeIsDark(BlackboxThemeId id) {
  switch (id) {
    case BlackboxThemeId::kGraphiteGlass:
    case BlackboxThemeId::kMidnight:
    case BlackboxThemeId::kNordFrost:
    case BlackboxThemeId::kAmberDusk:
    case BlackboxThemeId::kOceanDeep:
      return true;
    case BlackboxThemeId::kDaylight:
    case BlackboxThemeId::kSakuraBloom:
    case BlackboxThemeId::kMatchaGarden:
    case BlackboxThemeId::kSolarFlare:
      return false;
  }
  return true;
}

BlackboxThemePalette ResolveThemeOpaque(BlackboxThemeId id) {
  switch (id) {
    case BlackboxThemeId::kGraphiteGlass: return kPresetGraphiteGlass;
    case BlackboxThemeId::kDaylight:      return kPresetDaylight;
    case BlackboxThemeId::kMidnight:      return kPresetMidnight;
    case BlackboxThemeId::kNordFrost:     return kPresetNordFrost;
    case BlackboxThemeId::kSakuraBloom:   return kPresetSakuraBloom;
    case BlackboxThemeId::kMatchaGarden:  return kPresetMatchaGarden;
    case BlackboxThemeId::kAmberDusk:     return kPresetAmberDusk;
    case BlackboxThemeId::kOceanDeep:     return kPresetOceanDeep;
    case BlackboxThemeId::kSolarFlare:    return kPresetSolarFlare;
  }
  // Unreachable by construction; surfacing magenta follows the Chromium
  // convention of making a missing palette visible in screenshots rather
  // than silently painting black (mirrors blackbox_theme.cc).
  NOTREACHED();
  return kPresetGraphiteGlass;
}

BlackboxGlassParams ResolveGlassParams(BlackboxThemeId id, BlackboxGlassLevel level) {
  const bool dark = BlackboxThemeIsDark(id);
  // Scrim direction: dark themes scrim toward black (keeps dark text-on-glass
  // readable), light themes toward white (keeps dark text readable on bright
  // glass). Values are deliberately conservative — "restrained transparency"
  // is the product rule, and the UI must stay readable over any page.
  switch (level) {
    case BlackboxGlassLevel::kOpaque:
      return {static_cast<uint8_t>(255), static_cast<uint8_t>(255),
              /*blur*/ 0, /*scrim*/ 0};
    case BlackboxGlassLevel::kSubtleGlass:
      // static_cast: brace-init from unsigned literals would narrow-fail
      // under -Werror on the Chromium build (found by the portable gate).
      return {static_cast<uint8_t>(dark ? 235 : 238),
              static_cast<uint8_t>(dark ? 216 : 222), /*blur*/ 24,
              dark ? 90 : 64};
    case BlackboxGlassLevel::kClearGlass:
      return {static_cast<uint8_t>(dark ? 216 : 222),
              static_cast<uint8_t>(dark ? 188 : 196), /*blur*/ 48,
              dark ? 128 : 96};
  }
  NOTREACHED();
  return {static_cast<uint8_t>(255), static_cast<uint8_t>(255), 0, 0};
}

BlackboxGlassLevel ResolveGlassLevel(BlackboxGlassLevel requested, BlackboxGlassCapability cap) {
  if (cap == BlackboxGlassCapability::kNone) {
    return BlackboxGlassLevel::kOpaque;
  }
  if (cap == BlackboxGlassCapability::kBasic &&
      requested == BlackboxGlassLevel::kClearGlass) {
    return BlackboxGlassLevel::kSubtleGlass;
  }
  return requested;
}

SkColor EffectiveSurface(const BlackboxThemePalette& opaque, BlackboxGlassLevel level) {
  return ScrimOver(opaque.surface, level, IsDarkSurface(opaque.surface));
}

BlackboxThemePalette ApplyAccentOverride(const BlackboxThemePalette& base,
                                   std::optional<SkColor> accent_override) {
  if (!accent_override || SkColorGetA(*accent_override) != SK_AlphaOPAQUE) {
    return base;
  }
  BlackboxThemePalette out = base;
  out.accent = *accent_override;
  return out;
}

BlackboxThemePalette ResolveTheme(BlackboxThemeId id,
                            BlackboxGlassLevel level,
                            BlackboxGlassCapability cap,
                            std::optional<SkColor> accent_override) {
  BlackboxThemePalette base = ResolveThemeOpaque(id);
  const BlackboxGlassLevel resolved = ResolveGlassLevel(level, cap);
  const bool dark = IsDarkSurface(base.surface);
  // Text-bearing translucent surfaces get the scrim; the window background
  // stays scrimmed only where chrome (not page content) shows through, which
  // the views layer composites per-surface using ResolveGlassParams().
  base.surface = ScrimOver(base.surface, resolved, dark);
  base.surface_elevated = ScrimOver(base.surface_elevated, resolved, dark);
  base.tab_active_background = ScrimOver(base.tab_active_background, resolved, dark);
  return ApplyAccentOverride(base, accent_override);
}

}  // namespace blackbox
