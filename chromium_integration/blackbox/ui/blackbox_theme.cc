// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_theme.h"

namespace blackbox {

SkColor ResolveThemeToken(ThemeToken token, bool dark) {
  switch (token) {
    case ThemeToken::kObsidianBackground:
      return dark ? SkColorSetRGB(0x12, 0x15, 0x1D)   // #12151D
                  : SkColorSetRGB(0xF7, 0xF8, 0xFA);  // #F7F8FA
    case ThemeToken::kGraphiteSurface:
      return dark ? SkColorSetRGB(0x1B, 0x1F, 0x27)   // #1B1F27
                  : SkColorSetRGB(0xFF, 0xFF, 0xFF);  // #FFFFFF
    case ThemeToken::kSoftWhiteText:
      return dark ? SkColorSetRGB(0xE8, 0xEA, 0xED)   // #E8EAED
                  : SkColorSetRGB(0x20, 0x21, 0x24);  // #202124
    case ThemeToken::kTitaniumSilverSecondary:
      return dark ? SkColorSetRGB(0x9A, 0xA0, 0xA6)   // #9AA0A6
                  : SkColorSetRGB(0x5F, 0x63, 0x68);  // #5F6368
    case ThemeToken::kElectricBlueAccent:
      return dark ? SkColorSetRGB(0x3D, 0x7F, 0xFF)   // #3D7FFF
                  : SkColorSetRGB(0x2B, 0x5F, 0xD9);  // #2B5FD9 (AA on light)
    case ThemeToken::kVioletAccentSecondary:
      return dark ? SkColorSetRGB(0x8B, 0x5C, 0xFF)   // #8B5CFF
                  : SkColorSetRGB(0x6B, 0x3F, 0xE4);  // #6B3FE4 (AA on light)
    case ThemeToken::kEmeraldSuccess:
      return dark ? SkColorSetRGB(0x2E, 0xC4, 0x8A)   // #2EC48A
                  : SkColorSetRGB(0x18, 0x9B, 0x6C);  // #189B6C (AA on light)
  }
  return SK_ColorMAGENTA;  // unreachable; visible if a token is ever added
                            // without a case, per Chromium surface-color
                            // debugging convention.
}

}  // namespace blackbox
