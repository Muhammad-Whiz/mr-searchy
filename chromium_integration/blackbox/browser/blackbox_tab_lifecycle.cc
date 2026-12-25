// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_tab_lifecycle.h"

#include <algorithm>

namespace blackbox {

namespace {

bool IsHardProtected(const BlackboxTabState& tab) {
  // Mirrors TabActivity::is_protected() in the Rust service, extended with
  // playing_video and capturing (browser-side signals the service cannot see).
  return tab.audible || tab.playing_video || tab.uploading ||
         tab.downloading || tab.form_dirty || tab.capturing || tab.pinned;
}

}  // namespace

BlackboxTabSleepDecision EvaluateTabSleep(const BlackboxTabState& tab,
                                    const BlackboxTabSleepPolicy& policy,
                                    BlackboxMemoryPressure pressure) {
  if (IsHardProtected(tab)) {
    return BlackboxTabSleepDecision::kVetoProtected;
  }
  switch (pressure) {
    case BlackboxMemoryPressure::kNone:
      if (tab.idle_ms >= policy.standard_idle_ms) {
        return BlackboxTabSleepDecision::kSleepNow;
      }
      return BlackboxTabSleepDecision::kWatch;
    case BlackboxMemoryPressure::kModerate:
      if (tab.idle_ms >= policy.moderate_idle_ms) {
        return BlackboxTabSleepDecision::kSleepNow;
      }
      return BlackboxTabSleepDecision::kWatch;
    case BlackboxMemoryPressure::kCritical:
      // Handled in SweepTabsForSleep via MRU protection; single-tab view
      // reports eligibility, the sweep decides.
      return BlackboxTabSleepDecision::kSleepNow;
  }
  return BlackboxTabSleepDecision::kKeepActive;
}

BlackboxTabSweepResult SweepTabsForSleep(const std::vector<BlackboxTabState>& tabs,
                                   const BlackboxTabSleepPolicy& policy,
                                   BlackboxMemoryPressure pressure) {
  BlackboxTabSweepResult result;

  // Split: hard-protected (never sleep) vs eligible (unprotected), keeping
  // idle order for MRU logic.
  struct Eligible {
    int64_t tab_id;
    int64_t idle_ms;
  };
  std::vector<Eligible> eligible;

  for (const BlackboxTabState& tab : tabs) {
    if (IsHardProtected(tab)) {
      ++result.vetoed;
      continue;
    }
    ++result.eligible;
    if (pressure == BlackboxMemoryPressure::kNone &&
        tab.idle_ms < policy.standard_idle_ms) {
      continue;
    }
    if (pressure == BlackboxMemoryPressure::kModerate &&
        tab.idle_ms < policy.moderate_idle_ms) {
      continue;
    }
    eligible.push_back({tab.tab_id, tab.idle_ms});
  }

  // Longest-idle first: reclaim what has been dormant the longest. Ties are
  // broken by tab id for determinism.
  std::sort(eligible.begin(), eligible.end(),
            [](const Eligible& a, const Eligible& b) {
              if (a.idle_ms != b.idle_ms) {
                return a.idle_ms > b.idle_ms;
              }
              return a.tab_id < b.tab_id;
            });

  size_t quota = eligible.size();
  if (pressure == BlackboxMemoryPressure::kCritical) {
    const size_t mru_protected =
        static_cast<size_t>(std::max(0, policy.critical_mru_protected));
    quota = quota > mru_protected ? quota - mru_protected : 0;
  }
  if (policy.max_sleep_fraction_pct > 0 && policy.max_sleep_fraction_pct < 100) {
    const size_t cap = (static_cast<size_t>(result.eligible) *
                        static_cast<size_t>(policy.max_sleep_fraction_pct)) /
                       100;
    quota = std::min(quota, cap);
  }

  for (size_t i = 0; i < quota && i < eligible.size(); ++i) {
    result.sleep_now.push_back(eligible[i].tab_id);
  }
  return result;
}

}  // namespace blackbox
