// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// MINIMAL SkColor shim — bit layout and the accessors/setters the theme
// engine and the theme gate use. Bit layout matches Skia exactly:
// ARGB in a uint32_t, i.e. 0xAARRGGBB.
#ifndef THIRD_PARTY_SKIA_INCLUDE_CORE_SKCOLOR_H_
#define THIRD_PARTY_SKIA_INCLUDE_CORE_SKCOLOR_H_

#include <stdint.h>

typedef uint32_t SkColor;

#define SK_ColorTRANSPARENT 0x00000000
#define SK_ColorWHITE 0xFFFFFFFF
#define SK_ColorBLACK 0xFF000000
#define SK_ColorMAGENTA 0xFFFF00FF

// Alpha constants (same values as Skia's SkAlpha constants).
#define SK_AlphaTRANSPARENT 0x00
#define SK_AlphaOPAQUE 0xFF

// Skia's SkColorSetARGB is a macro (pure arithmetic), so it works in
// constant expressions; the shim keeps SkColorSetRGB constexpr for the same
// reason — the theme presets are constexpr tables.
// HOST-VERIFICATION NOTE: confirm constexpr-ness of the pinned tree's
// SkColorSetRGB during Phase B step 8; if upstream is non-constexpr there,
// the preset tables must become `static const` (recorded in the M1 report).
inline constexpr SkColor SkColorSetARGB(unsigned a, unsigned r, unsigned g,
                                        unsigned b) {
  return static_cast<SkColor>(static_cast<uint32_t>(a) << 24) |
         static_cast<SkColor>(static_cast<uint32_t>(r) << 16) |
         static_cast<SkColor>(static_cast<uint32_t>(g) << 8) |
         static_cast<SkColor>(static_cast<uint32_t>(b));
}

inline constexpr SkColor SkColorSetRGB(unsigned r, unsigned g, unsigned b) {
  return SkColorSetARGB(0xFF, r, g, b);
}

inline constexpr unsigned SkColorGetA(SkColor c) {
  return (c >> 24) & 0xFF;
}
inline constexpr unsigned SkColorGetR(SkColor c) {
  return (c >> 16) & 0xFF;
}
inline constexpr unsigned SkColorGetG(SkColor c) {
  return (c >> 8) & 0xFF;
}
inline constexpr unsigned SkColorGetB(SkColor c) {
  return c & 0xFF;
}

inline constexpr SkColor SkColorSetA(SkColor c, unsigned a) {
  return (c & 0x00FFFFFFu) | (static_cast<SkColor>(a) << 24);
}

#endif  // THIRD_PARTY_SKIA_INCLUDE_CORE_SKCOLOR_H_
