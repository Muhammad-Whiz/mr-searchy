// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox feature flags. Every product behavior toggle starts here so
// flags are discoverable (about:flags), testable, and auditable in one place.

#ifndef CHROME_BROWSER_BLACKBOX_COMMON_BB_BLACKBOX_FEATURES_H_
#define CHROME_BROWSER_BLACKBOX_COMMON_BB_BLACKBOX_FEATURES_H_

#include "base/feature_list.h"

namespace blackbox {

// Startup critical-path metrics collection (UMA histograms).
BASE_DECLARE_FEATURE(kStartupMetrics);

// Bridge between the Chromium browser process and the out-of-process Rust
// workspace service. Disabled until the service contract is frozen (M3).
BASE_DECLARE_FEATURE(kWorkspaceServiceBridge);

bool IsWorkspaceServiceBridgeEnabled();

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_COMMON_BB_BLACKBOX_FEATURES_H_
