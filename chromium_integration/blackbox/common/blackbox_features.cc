// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/common/blackbox_features.h"

namespace blackbox {

BASE_FEATURE(kStartupMetrics,
             "BlackboxStartupMetrics",
             base::FEATURE_ENABLED_BY_DEFAULT);

BASE_FEATURE(kWorkspaceServiceBridge,
             "BlackboxWorkspaceServiceBridge",
             base::FEATURE_DISABLED_BY_DEFAULT);

bool IsWorkspaceServiceBridgeEnabled() {
  return base::FeatureList::IsEnabled(kWorkspaceServiceBridge);
}

BASE_FEATURE(kNetAccelerator,
             "BlackboxNetAccelerator",
             base::FEATURE_DISABLED_BY_DEFAULT);

bool IsNetAcceleratorEnabled() {
  return base::FeatureList::IsEnabled(kNetAccelerator);
}

BASE_FEATURE(kTabSleep,
             "BlackboxTabSleep",
             base::FEATURE_DISABLED_BY_DEFAULT);

bool IsTabSleepEnabled() {
  return base::FeatureList::IsEnabled(kTabSleep);
}

}  // namespace blackbox
