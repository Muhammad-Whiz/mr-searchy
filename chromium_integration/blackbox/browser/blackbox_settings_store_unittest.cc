// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_settings_store.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace blackbox {

TEST(BlackboxSettingsStoreTest, DefaultsAreTheShippedProductDefaults) {
  const auto d = BlackboxSettingsStore::Defaults();
  EXPECT_EQ(d.theme, BlackboxThemeId::kGraphiteGlass);
  EXPECT_EQ(d.glass, BlackboxGlassLevel::kSubtleGlass);
  EXPECT_EQ(d.default_engine, BlackboxSearchEngine::kGoogle);
  EXPECT_FALSE(d.accent_override);
  EXPECT_FALSE(d.reduced_motion);
  EXPECT_TRUE(d.ask_download_location);
}

TEST(BlackboxSettingsStoreTest, EnumClampsRepairUnknownValues) {
  BlackboxSettingsStore store;
  // 9 themes: valid 0..8; 9+ and negatives clamp to the default.
  EXPECT_EQ(store.SetTheme(3), BlackboxThemeId::kNordFrost);
  EXPECT_EQ(store.SetTheme(9), BlackboxThemeId::kGraphiteGlass);
  EXPECT_EQ(store.SetTheme(-1), BlackboxThemeId::kGraphiteGlass);
  // 3 glass levels; 6 engines.
  EXPECT_EQ(store.SetGlassLevel(2), BlackboxGlassLevel::kClearGlass);
  EXPECT_EQ(store.SetGlassLevel(3), BlackboxGlassLevel::kSubtleGlass);
  EXPECT_EQ(store.SetEngine(1), BlackboxSearchEngine::kDuckDuckGo);
  EXPECT_EQ(store.SetEngine(6), BlackboxSearchEngine::kGoogle);
  EXPECT_EQ(store.current().glass, BlackboxGlassLevel::kSubtleGlass);
}

TEST(BlackboxSettingsStoreTest, DirtyTrackingReflectsRealChanges) {
  BlackboxSettingsStore store;
  EXPECT_FALSE(store.has_changes());
  store.SetReducedMotion(true);
  EXPECT_TRUE(store.has_changes());
  store.ClearDirty();
  EXPECT_FALSE(store.has_changes());
  // Writing the SAME value again must not dirty the store.
  store.SetReducedMotion(true);
  EXPECT_FALSE(store.has_changes());
  store.SetReducedMotion(false);
  EXPECT_TRUE(store.has_changes());
}

TEST(BlackboxSettingsStoreTest, LoadFromIntsReportsRepairs) {
  BlackboxSettingsStore store;
  // All values in range -> clean load.
  EXPECT_TRUE(store.LoadFromInts(0, 0, 2, false, 0xFF000000, false, true));
  EXPECT_EQ(store.current().theme, BlackboxThemeId::kGraphiteGlass);
  EXPECT_EQ(store.current().default_engine, BlackboxSearchEngine::kBing);
  // Corrupted prefs: out-of-range ints are repaired to defaults, and the
  // return value says at least one field was fixed.
  EXPECT_FALSE(store.LoadFromInts(77, 42, 99, true, 0xFF112233, true, false));
  EXPECT_EQ(store.current().theme, BlackboxThemeId::kGraphiteGlass);
  EXPECT_EQ(store.current().glass, BlackboxGlassLevel::kSubtleGlass);
  EXPECT_EQ(store.current().default_engine, BlackboxSearchEngine::kGoogle);
  EXPECT_TRUE(store.current().reduced_motion);  // booleans pass through
  EXPECT_TRUE(store.has_changes());
}

TEST(BlackboxSettingsStoreTest, AccentOverrideRoundTrip) {
  BlackboxSettingsStore store;
  store.SetAccentOverride(true, 0xFF3366AA);
  EXPECT_TRUE(store.current().accent_override);
  EXPECT_EQ(store.current().accent_argb, 0xFF3366AAu);
  EXPECT_TRUE(store.has_changes());
  store.ClearDirty();
  store.SetAccentOverride(true, 0xFF3366AA);  // identical -> no change
  EXPECT_FALSE(store.has_changes());
}

}  // namespace blackbox
