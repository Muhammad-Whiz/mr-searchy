// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_settings_store.h"

namespace blackbox {

namespace {

// Bounds mirror the shipped enums; keep in sync (the theme gate already
// enforces 9 themes; engines are pinned by the omnibox resolver tests).
constexpr int kThemeCount = 9;
constexpr int kGlassCount = 3;
constexpr int kEngineCount = 6;

template <typename E>
E ClampEnum(int value, int valid_count, E fallback) {
  if (value < 0 || value >= valid_count) {
    return fallback;
  }
  return static_cast<E>(value);
}

}  // namespace

BlackboxSettings BlackboxSettingsStore::Defaults() {
  return BlackboxSettings{};
}

const BlackboxSettings& BlackboxSettingsStore::current() const {
  return settings_;
}

BlackboxThemeId BlackboxSettingsStore::SetTheme(int theme_as_int) {
  const BlackboxThemeId applied =
      ClampEnum(theme_as_int, kThemeCount, Defaults().theme);
  if (applied != settings_.theme) {
    settings_.theme = applied;
    dirty_ = true;
  }
  return applied;
}

BlackboxGlassLevel BlackboxSettingsStore::SetGlassLevel(int level_as_int) {
  const BlackboxGlassLevel applied =
      ClampEnum(level_as_int, kGlassCount, Defaults().glass);
  if (applied != settings_.glass) {
    settings_.glass = applied;
    dirty_ = true;
  }
  return applied;
}

BlackboxSearchEngine BlackboxSettingsStore::SetEngine(int engine_as_int) {
  const BlackboxSearchEngine applied =
      ClampEnum(engine_as_int, kEngineCount, Defaults().default_engine);
  if (applied != settings_.default_engine) {
    settings_.default_engine = applied;
    dirty_ = true;
  }
  return applied;
}

void BlackboxSettingsStore::SetAccentOverride(bool enabled, uint32_t argb) {
  if (enabled != settings_.accent_override || argb != settings_.accent_argb) {
    settings_.accent_override = enabled;
    settings_.accent_argb = argb;
    dirty_ = true;
  }
}

void BlackboxSettingsStore::SetReducedMotion(bool reduced) {
  if (reduced != settings_.reduced_motion) {
    settings_.reduced_motion = reduced;
    dirty_ = true;
  }
}

void BlackboxSettingsStore::SetAskDownloadLocation(bool ask) {
  if (ask != settings_.ask_download_location) {
    settings_.ask_download_location = ask;
    dirty_ = true;
  }
}

bool BlackboxSettingsStore::LoadFromInts(int theme, int glass, int engine,
                                   bool accent_override, uint32_t accent_argb,
                                   bool reduced_motion,
                                   bool ask_download_location) {
  const BlackboxSettings defaults = Defaults();
  bool all_in_range = true;
  if (theme < 0 || theme >= kThemeCount) {
    all_in_range = false;
  }
  if (glass < 0 || glass >= kGlassCount) {
    all_in_range = false;
  }
  if (engine < 0 || engine >= kEngineCount) {
    all_in_range = false;
  }
  settings_.theme = ClampEnum(theme, kThemeCount, defaults.theme);
  settings_.glass = ClampEnum(glass, kGlassCount, defaults.glass);
  settings_.default_engine =
      ClampEnum(engine, kEngineCount, defaults.default_engine);
  settings_.accent_override = accent_override;
  settings_.accent_argb = accent_argb;
  settings_.reduced_motion = reduced_motion;
  settings_.ask_download_location = ask_download_location;
  dirty_ = true;  // a load is a change relative to the in-memory defaults
  return all_in_range;
}

bool BlackboxSettingsStore::has_changes() const {
  return dirty_;
}

void BlackboxSettingsStore::ClearDirty() {
  dirty_ = false;
}

}  // namespace blackbox
