// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license;
// upstream Chromium code retains its own license (see LICENSE.md at repo root).
//
// Product version constant. Kept in one place; surfaced in the UA token and
// diagnostics. Must stay in sync with the release channel definitions in
// docs/implementation/ROADMAP.md.

#ifndef CHROME_BROWSER_BLACKBOX_COMMON_BB_BLACKBOX_VERSION_H_
#define CHROME_BROWSER_BLACKBOX_COMMON_BB_BLACKBOX_VERSION_H_

namespace blackbox {

inline constexpr char kBlackboxVersion[] = "0.1.0-alpha0";

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_COMMON_BB_BLACKBOX_VERSION_H_
