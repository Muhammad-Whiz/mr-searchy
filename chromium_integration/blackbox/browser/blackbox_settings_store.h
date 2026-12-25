// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox settings store — M1 settings model (roadmap task 1.8). Typed,
// clamped, and change-tracked. Chromium prefs persistence is the views-side
// wiring on the build host; the model's validation rules live here because
// a corrupted prefs file must degrade to DEFAULTS, never to a crash and
// never to a half-initialized UI.
//
// Encoded policy (test-pinned):
//   * Every enum field clamps unknown integers to its default (9 themes,
//     3 glass levels, 6 engines are exactly the shipped sets).
//   * Accent override is optional; when absent the theme accent is used.
//   * Reduced-motion defaults to false and is honored by the motion system.
//   * Any change sets the dirty flag; persistence wiring clears it after a
//     successful write. has_changes() is what triggers "settings changed"
//     broadcast to the UI.

#ifndef CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_SETTINGS_STORE_H_
#define CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_SETTINGS_STORE_H_

#include <stdint.h>

#include <optional>

#include "chrome/browser/blackbox/browser/blackbox_omnibox_resolver.h"
#include "chrome/browser/blackbox/ui/blackbox_theme_engine.h"

namespace blackbox {

struct BlackboxSettings {
  BlackboxThemeId theme = BlackboxThemeId::kGraphiteGlass;   // signature default
  BlackboxGlassLevel glass = BlackboxGlassLevel::kSubtleGlass;
  bool accent_override = false;
  uint32_t accent_argb = 0xFF4C8DFF;             // used only when override
  BlackboxSearchEngine default_engine = BlackboxSearchEngine::kGoogle;
  bool reduced_motion = false;
  bool ask_download_location = true;
};

class BlackboxSettingsStore {
 public:
  // Current settings (validated).
  const BlackboxSettings& current() const;

  // The defaults every corrupted value clamps to.
  static BlackboxSettings Defaults();

  // Typed setters. Each returns the effective (post-clamp) value and marks
  // the store dirty on change.
  BlackboxThemeId SetTheme(int theme_as_int);
  BlackboxGlassLevel SetGlassLevel(int level_as_int);
  BlackboxSearchEngine SetEngine(int engine_as_int);
  void SetAccentOverride(bool enabled, uint32_t argb);
  void SetReducedMotion(bool reduced);
  void SetAskDownloadLocation(bool ask);

  // Load path: accepts raw ints as they would arrive from prefs and clamps
  // every unknown value to its default. Returns true when every field was
  // in-range (false => at least one value was repaired).
  bool LoadFromInts(int theme, int glass, int engine, bool accent_override,
                    uint32_t accent_argb, bool reduced_motion,
                    bool ask_download_location);

  bool has_changes() const;
  void ClearDirty();

 private:
  BlackboxSettings settings_ = Defaults();
  bool dirty_ = false;
};

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_SETTINGS_STORE_H_
