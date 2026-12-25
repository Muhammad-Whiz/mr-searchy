// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Startup critical-path timestamps for the performance program
// (docs/05-performance/performance-plan.md). Milestone-0 scope: process start
// and first window shown. Nothing is uploaded anywhere in this milestone —
// histograms are emitted locally, gated by the kStartupMetrics feature flag.

#ifndef CHROME_BROWSER_BLACKBOX_BROWSER_BB_BLACKBOX_STARTUP_METRICS_H_
#define CHROME_BROWSER_BLACKBOX_BROWSER_BB_BLACKBOX_STARTUP_METRICS_H_

#include "base/time/time.h"

namespace blackbox {

class BlackboxStartupMetrics {
 public:
  // Process-lifetime singleton; Chromium startup is single-threaded at the
  // call sites used here.
  static BlackboxStartupMetrics* Get();

  // Call as early as possible in browser process startup.
  void RecordProcessStart();

  // Call when the first browser window becomes visible.
  void RecordFirstWindowShown();

  base::TimeDelta FirstWindowShownDeltaForTesting() const;

 private:
  BlackboxStartupMetrics() = default;

  base::TimeTicks process_start_;
  base::TimeTicks first_window_shown_;
  bool reported_ = false;
};

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_BROWSER_BB_BLACKBOX_STARTUP_METRICS_H_
