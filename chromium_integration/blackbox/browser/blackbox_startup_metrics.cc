// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_startup_metrics.h"

#include "base/metrics/histogram_functions.h"
#include "base/no_destructor.h"
#include "chrome/browser/blackbox/common/blackbox_features.h"

namespace blackbox {

BlackboxStartupMetrics* BlackboxStartupMetrics::Get() {
  static base::NoDestructor<BlackboxStartupMetrics> instance;
  return instance.get();
}

void BlackboxStartupMetrics::RecordProcessStart() {
  if (process_start_.is_null()) {
    process_start_ = base::TimeTicks::Now();
  }
}

void BlackboxStartupMetrics::RecordFirstWindowShown() {
  if (first_window_shown_.is_null()) {
    first_window_shown_ = base::TimeTicks::Now();
  }
  if (reported_ || process_start_.is_null()) {
    return;
  }
  reported_ = true;
  if (base::FeatureList::IsEnabled(kStartupMetrics)) {
    base::UmaHistogramTimes("Blackbox.Startup.FirstWindowShown",
                            first_window_shown_ - process_start_);
  }
}

base::TimeDelta BlackboxStartupMetrics::FirstWindowShownDeltaForTesting()
    const {
  if (process_start_.is_null() || first_window_shown_.is_null()) {
    return base::TimeDelta();
  }
  return first_window_shown_ - process_start_;
}

}  // namespace blackbox
