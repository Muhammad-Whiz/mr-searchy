// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox tab lifecycle — the browser-process decision point for putting
// background tabs to sleep. The veto policy mirrors the Rust service
// (services/blackbox-workspace-core/src/lifecycle.rs): media, form input, uploads,
// downloads and pinned tabs are NEVER put to sleep, regardless of idle time.
// This module adds the orchestration the Rust veto point does not own:
// memory-pressure escalation, a mass-sleep fraction cap (sleeping most tabs
// at once is a UX cliff, not a win), and MRU protection.
//
// Wiring (M2, patch 0002): a TabStripModelObserver feeds TabState snapshots;
// decisions returned here are executed through the session restore path.
// The logic below is deliberately UI-free and side-effect-free so the
// decision policy is unit-testable without a live browser.

#ifndef CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_TAB_LIFECYCLE_H_
#define CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_TAB_LIFECYCLE_H_

#include <stdint.h>

#include <vector>

namespace blackbox {

// Snapshot of one background tab's live state, produced by the observer.
struct BlackboxTabState {
  int64_t tab_id = 0;

  // --- hard-protection signals (any true => sleep vetoed, mirroring the
  // --- Rust veto policy) ---
  bool audible = false;         // audio or microphone in use
  bool playing_video = false;   // visible video playing
  bool uploading = false;       // POST/upload/WebRTC-send in flight
  bool downloading = false;     // download owned by this tab in flight
  bool form_dirty = false;      // uncommitted form input exists
  bool capturing = false;       // screen capture / cast / WebLock held
  bool pinned = false;          // user pinned

  // Recency, in "ticks ago" supplied by the caller (monotonic clock diff in
  // ms). Using a caller-supplied delta keeps this module clock-skew-safe and
  // testable without a live clock.
  int64_t idle_ms = 0;
};

enum class BlackboxMemoryPressure {
  kNone,
  kModerate,   // renderer hint level
  kCritical,   // system memory pressure event
};

enum class BlackboxTabSleepDecision {
  kKeepActive,    // protected now, for policy reasons
  kVetoProtected, // hard-protected: NEVER sleep while signals hold
  kSleepNow,      // eligible and thresholds met
  kWatch,         // eligible but below threshold
};

struct BlackboxTabSleepPolicy {
  // Standard idle threshold at kNone pressure.
  int64_t standard_idle_ms = 60 * 60 * 1000;       // 60 minutes
  // Aggressive threshold at kModerate pressure.
  int64_t moderate_idle_ms = 15 * 60 * 1000;       // 15 minutes
  // At kCritical pressure every eligible tab sleeps, except the N most
  // recently active background tabs.
  int critical_mru_protected = 3;
  // Fraction cap: never sleep more than this share of eligible background
  // tabs in one sweep (prevents mass-sleep UX cliffs during pressure spikes).
  int max_sleep_fraction_pct = 60;
};

struct BlackboxTabSweepResult {
  std::vector<int64_t> sleep_now;      // tab ids to sleep this sweep
  int vetoed = 0;                      // hard-protected count (diagnostics)
  int eligible = 0;                    // unprotected count (diagnostics)
};

// Single-tab decision (diagnostics + tests + the observer fast path).
BlackboxTabSleepDecision EvaluateTabSleep(const BlackboxTabState& tab,
                                    const BlackboxTabSleepPolicy& policy,
                                    BlackboxMemoryPressure pressure);

// Batch sweep over background tabs: applies protection vetoes, thresholds,
// the MRU protection at critical pressure, and the fraction cap. Input order
// is arbitrary; output is deterministic given the same input.
BlackboxTabSweepResult SweepTabsForSleep(const std::vector<BlackboxTabState>& tabs,
                                   const BlackboxTabSleepPolicy& policy,
                                   BlackboxMemoryPressure pressure);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_TAB_LIFECYCLE_H_
