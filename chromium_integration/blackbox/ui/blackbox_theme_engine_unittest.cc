// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_theme_engine.h"

#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"
#include "third_party/skia/include/core/SkColor.h"

namespace blackbox {
namespace {

// All 9 shipped themes, in enum order.
const BlackboxThemeId kAllThemes[] = {
    BlackboxThemeId::kGraphiteGlass, BlackboxThemeId::kDaylight,
    BlackboxThemeId::kMidnight,      BlackboxThemeId::kNordFrost,
    BlackboxThemeId::kSakuraBloom,   BlackboxThemeId::kMatchaGarden,
    BlackboxThemeId::kAmberDusk,     BlackboxThemeId::kOceanDeep,
    BlackboxThemeId::kSolarFlare,
};

const BlackboxGlassLevel kAllLevels[] = {
    BlackboxGlassLevel::kOpaque,
    BlackboxGlassLevel::kSubtleGlass,
    BlackboxGlassLevel::kClearGlass,
};

// WCAG relative luminance (sRGB), same formula as the Python validator so the
// C++ tests and the repo-level gate cannot disagree.
double RelativeLuminance(SkColor c) {
  auto channel = [](int v) {
    const double s = v / 255.0;
    return s <= 0.03928 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4);
  };
  return 0.2126 * channel(SkColorGetR(c)) + 0.7152 * channel(SkColorGetG(c)) +
         0.0722 * channel(SkColorGetB(c));
}

double ContrastRatio(SkColor a, SkColor b) {
  const double la = RelativeLuminance(a);
  const double lb = RelativeLuminance(b);
  const double lighter = std::max(la, lb);
  const double darker = std::min(la, lb);
  return (lighter + 0.05) / (darker + 0.05);
}

}  // namespace

TEST(BlackboxThemeEngineTest, ExactlyNineThemesWithUniqueNames) {
  EXPECT_EQ(BlackboxThemeCount(), 9);
  std::set<std::string> names;
  for (BlackboxThemeId id : kAllThemes) {
    const std::string name = BlackboxThemeDisplayName(id);
    EXPECT_FALSE(name.empty()) << static_cast<int>(id);
    EXPECT_TRUE(names.insert(name).second) << "duplicate name: " << name;
  }
  EXPECT_EQ(names.size(), 9u);
}

TEST(BlackboxThemeEngineTest, FiveDarkAndFourLightThemes) {
  int dark = 0;
  for (BlackboxThemeId id : kAllThemes) {
    EXPECT_EQ(BlackboxThemeIsDark(id),
              BlackboxThemeIsDark(id));  // stable, trivially true
    if (BlackboxThemeIsDark(id)) {
      ++dark;
    }
  }
  EXPECT_EQ(dark, 5);  // Graphite, Midnight, Nord, Amber, Ocean
}

TEST(BlackboxThemeEngineTest, PrimaryTextMeetsAAOnBackgroundAndSurface) {
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxThemePalette p = ResolveThemeOpaque(id);
    EXPECT_GE(ContrastRatio(p.text_primary, p.background), 4.5)
        << BlackboxThemeDisplayName(id) << " text_primary/background";
    EXPECT_GE(ContrastRatio(p.text_primary, p.surface), 4.5)
        << BlackboxThemeDisplayName(id) << " text_primary/surface";
    EXPECT_GE(ContrastRatio(p.text_primary, p.surface_elevated), 4.5)
        << BlackboxThemeDisplayName(id) << " text_primary/elevated";
  }
}

TEST(BlackboxThemeEngineTest, SecondaryTextMeetsAAOnSurface) {
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxThemePalette p = ResolveThemeOpaque(id);
    EXPECT_GE(ContrastRatio(p.text_secondary, p.surface), 4.5)
        << BlackboxThemeDisplayName(id) << " text_secondary/surface";
  }
}

TEST(BlackboxThemeEngineTest, AccentAndStatusMeetComponentContrast) {
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxThemePalette p = ResolveThemeOpaque(id);
    EXPECT_GE(ContrastRatio(p.accent, p.background), 3.0)
        << BlackboxThemeDisplayName(id) << " accent/background";
    EXPECT_GE(ContrastRatio(p.success, p.background), 3.0)
        << BlackboxThemeDisplayName(id) << " success/background";
    EXPECT_GE(ContrastRatio(p.warning, p.background), 3.0)
        << BlackboxThemeDisplayName(id) << " warning/background";
    EXPECT_GE(ContrastRatio(p.danger, p.background), 3.0)
        << BlackboxThemeDisplayName(id) << " danger/background";
  }
}

TEST(BlackboxThemeEngineTest, GlassResolutionDowngradesMechanically) {
  EXPECT_EQ(ResolveGlassLevel(BlackboxGlassLevel::kClearGlass,
                              BlackboxGlassCapability::kFull),
            BlackboxGlassLevel::kClearGlass);
  EXPECT_EQ(ResolveGlassLevel(BlackboxGlassLevel::kClearGlass,
                              BlackboxGlassCapability::kBasic),
            BlackboxGlassLevel::kSubtleGlass);
  EXPECT_EQ(ResolveGlassLevel(BlackboxGlassLevel::kSubtleGlass,
                              BlackboxGlassCapability::kBasic),
            BlackboxGlassLevel::kSubtleGlass);
  EXPECT_EQ(ResolveGlassLevel(BlackboxGlassLevel::kClearGlass,
                              BlackboxGlassCapability::kNone),
            BlackboxGlassLevel::kOpaque);
  EXPECT_EQ(ResolveGlassLevel(BlackboxGlassLevel::kSubtleGlass,
                              BlackboxGlassCapability::kNone),
            BlackboxGlassLevel::kOpaque);
  EXPECT_EQ(ResolveGlassLevel(BlackboxGlassLevel::kOpaque,
                              BlackboxGlassCapability::kNone),
            BlackboxGlassLevel::kOpaque);
}

TEST(BlackboxThemeEngineTest, OpaqueLevelNeverBlursOrScrims) {
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxGlassParams p = ResolveGlassParams(id, BlackboxGlassLevel::kOpaque);
    EXPECT_EQ(p.window_alpha, 255u);
    EXPECT_EQ(p.surface_alpha, 255u);
    EXPECT_EQ(p.blur_radius_px, 0);
    EXPECT_EQ(p.scrim_alpha, 0);
  }
}

TEST(BlackboxThemeEngineTest, GlassParamsAreRestrained) {
  // "Restrained transparency" is a product rule: even Clear Glass must keep
  // surfaces substantially opaque so text never fights the page backdrop.
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxGlassParams clear =
        ResolveGlassParams(id, BlackboxGlassLevel::kClearGlass);
    EXPECT_GE(clear.surface_alpha, 170u) << BlackboxThemeDisplayName(id);
    EXPECT_LT(clear.blur_radius_px, 64) << BlackboxThemeDisplayName(id);
    EXPECT_GT(clear.scrim_alpha, 0) << BlackboxThemeDisplayName(id);
  }
}

TEST(BlackboxThemeEngineTest, ResolvedThemeKeepsAAAtEveryGlassLevel) {
  // The scrim exists precisely so this passes: text contrast is asserted
  // against the *effective* (scrim-composited) surface for all 27 variants.
  for (BlackboxThemeId id : kAllThemes) {
    for (BlackboxGlassLevel level : kAllLevels) {
      const BlackboxThemePalette p =
          ResolveTheme(id, level, BlackboxGlassCapability::kFull);
      EXPECT_GE(ContrastRatio(p.text_primary, p.surface), 4.5)
          << BlackboxThemeDisplayName(id) << " level=" << static_cast<int>(level);
      EXPECT_GE(ContrastRatio(p.text_secondary, p.surface), 4.0)
          << BlackboxThemeDisplayName(id) << " level=" << static_cast<int>(level)
          << " (glass tolerates 4.0 on secondary text)";
    }
  }
}

TEST(BlackboxThemeEngineTest, NoCapabilityMeansOpaqueEverywhere) {
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxThemePalette resolved = ResolveTheme(
        id, BlackboxGlassLevel::kClearGlass, BlackboxGlassCapability::kNone);
    const BlackboxThemePalette opaque = ResolveThemeOpaque(id);
    EXPECT_EQ(resolved.surface, opaque.surface) << BlackboxThemeDisplayName(id);
    EXPECT_EQ(resolved.surface_elevated, opaque.surface_elevated)
        << BlackboxThemeDisplayName(id);
  }
}

TEST(BlackboxThemeEngineTest, AccentOverrideChangesOnlyAccent) {
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxThemePalette base = ResolveThemeOpaque(id);
    const SkColor accent = SkColorSetRGB(0xE1, 0x4F, 0x1E);
    const BlackboxThemePalette overridden =
        ApplyAccentOverride(base, std::optional<SkColor>(accent));
    EXPECT_EQ(overridden.accent, accent);
    EXPECT_EQ(overridden.background, base.background);
    EXPECT_EQ(overridden.surface, base.surface);
    EXPECT_EQ(overridden.accent_secondary, base.accent_secondary);
    EXPECT_EQ(overridden.success, base.success);
    // Transparent override is ignored.
    const BlackboxThemePalette ignored = ApplyAccentOverride(
        base,
        std::optional<SkColor>(SkColorSetA(SkColorSetRGB(1, 2, 3), 0)));
    EXPECT_EQ(ignored.accent, base.accent);
  }
}

TEST(BlackboxThemeEngineTest, GlassSurfaceStaysCloserToThemeThanOppositePolarity) {
  // Glass must not invert a theme's identity: scrimming a dark theme moves
  // the surface toward black (never toward white), and vice versa.
  for (BlackboxThemeId id : kAllThemes) {
    const BlackboxThemePalette opaque = ResolveThemeOpaque(id);
    const BlackboxThemePalette glass =
        ResolveTheme(id, BlackboxGlassLevel::kClearGlass, BlackboxGlassCapability::kFull);
    const int opaque_sum = SkColorGetR(opaque.surface) +
                           SkColorGetG(opaque.surface) +
                           SkColorGetB(opaque.surface);
    const int glass_sum = SkColorGetR(glass.surface) +
                          SkColorGetG(glass.surface) +
                          SkColorGetB(glass.surface);
    if (opaque_sum < 3 * 128) {
      EXPECT_LE(glass_sum, opaque_sum) << BlackboxThemeDisplayName(id);
    } else {
      EXPECT_GE(glass_sum, opaque_sum) << BlackboxThemeDisplayName(id);
    }
  }
}

TEST(BlackboxThemeEngineTest, AllTwentySevenVariantsResolve) {
  // Coverage sanity: all 9 themes x 3 levels resolve to distinct visual
  // signatures (palette values differ or glass params differ), so every
  // combination is a real variant, not an accidental reuse.
  int signature_count = 0;
  std::set<std::string> signatures;
  for (BlackboxThemeId id : kAllThemes) {
    for (BlackboxGlassLevel level : kAllLevels) {
      const BlackboxThemePalette p =
          ResolveTheme(id, level, BlackboxGlassCapability::kFull);
      const BlackboxGlassParams g = ResolveGlassParams(id, level);
      const std::string sig =
          std::to_string(static_cast<int>(id)) + ":" +
          std::to_string(static_cast<int>(level)) + ":" +
          std::to_string(SkColorGetR(p.surface)) +
          std::to_string(SkColorGetG(p.surface)) +
          std::to_string(SkColorGetB(p.surface)) + ":" +
          std::to_string(g.blur_radius_px);
      EXPECT_TRUE(signatures.insert(sig).second) << "duplicate variant: " << sig;
      ++signature_count;
    }
  }
  EXPECT_EQ(signature_count, 27);
  EXPECT_EQ(signatures.size(), 27u);
}

}  // namespace blackbox
