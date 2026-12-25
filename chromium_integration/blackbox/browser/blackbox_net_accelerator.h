// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.
//
// Blackbox Net Accelerator — the client-side speed system for slow and
// high-latency connections. It works by spending idle time BEFORE navigation:
//
//   * while the user types in the omnibox, the most probable destinations get
//     preconnected (TCP+TLS handshake warmed, HTTP/2+QUIC where supported);
//   * DNS for likely destinations is prefetched in parallel;
//   * both are budget-capped so speculative traffic stays polite.
//
// Honesty note: no proxying, no traffic rewriting, no magic — the network
// stack is upstream Chromium's (already HTTP/3 + QUIC capable). What this
// module adds is *prediction and timing*: handshakes start while the user is
// still typing instead of after navigation commits. Real gains must be
// measured on the performance baseline (docs/implementation/PERFORMANCE_BASELINE.md);
// nothing here claims numbers before they are measured.
//
// Low-bandwidth profile: the same prediction is worth MORE on slow links
// (every saved round trip is a full RTT), but speculative traffic itself is
// the scarce resource there — so the budget scales DOWN with quality while
// the warm-up STARTS EARLIER (search-intent plan fires on omnibox focus,
// before the first keystroke). The defer advice exposes the resource-class
// policy the net layer applies in M2; it is a policy enum here, not a hook
// into //net.
//
// The scoring core is pure (no net/, no chrome/ deps) and unit-testable; the
// actual socket work is delegated to BlackboxPreconnectExecutor, which the views
// layer binds to net::PreconnectManager (M2 patch). The same policy exists
// as a Rust service (services/blackbox-net-accel) for the out-of-process path;
// this file is the in-process source of truth until that bridge is enabled.

#ifndef CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_NET_ACCELERATOR_H_
#define CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_NET_ACCELERATOR_H_

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "base/strings/string_piece.h"
#include "url/gurl.h"

namespace blackbox {

// One learned destination: how often and how recently the user reached it.
struct BlackboxDestinationRecord {
  std::string origin;        // "https://example.com" (scheme://host[:port])
  int visits = 0;            // session-scoped visit count
  int64_t last_visit_ms = 0; // monotonic clock at last navigation commit
};

enum class BlackboxNetAction {
  kPreconnect,  // TCP(+TLS) warm-up for the origin
  kDnsPrefetch, // resolve DNS only
};

struct BlackboxNetPlanItem {
  GURL origin;
  BlackboxNetAction action;
  double score;  // ordering score, diagnostic
};

struct BlackboxNetBudget {
  size_t max_preconnects = 3;
  size_t max_dns_prefetches = 8;
  // Ignore destinations not visited within this window.
  int64_t recency_window_ms = 14LL * 24 * 60 * 60 * 1000;  // 14 days
};

// Interface to the real network work. The views/net layer implements this;
// tests use a recording fake. Design keeps this module independent of //net.
class BlackboxPreconnectExecutor {
 public:
  virtual ~BlackboxPreconnectExecutor() = default;
  virtual void Preconnect(const GURL& origin) = 0;
  virtual void DnsPrefetch(const GURL& origin) = 0;
};

// ---------------------------------------------------------------- quality
//
// Coarse connection-quality buckets from Network Quality Estimator-style
// inputs (RTT and downlink bandwidth). The views/net layer feeds real NQE
// values in M2; here the classification is pure and unit-tested.
enum class BlackboxNetQuality {
  kUnknown,      // no valid measurements — use default (fast) budget
  kFast,         // responsive and wide
  kConstrained,  // usable but limited
  kSlow,         // high RTT or narrow pipe: every round trip hurts
};

BlackboxNetQuality BlackboxClassifyNetQuality(int64_t rtt_ms, int downlink_kbps);

// Quality-scaled politeness budget. On slow links fewer targets get warmed
// (speculation itself is the scarce resource), but the ONE target that is
// warmed is the one the user is nearly certain to need (see
// BuildSearchIntentPlan).
BlackboxNetBudget BlackboxNetBudgetForQuality(BlackboxNetQuality quality);

// Resource-class deferral advice for the net layer (M2 wiring): what to
// deprioritize when the connection is constrained. Policy only — no //net
// dependency here.
enum class BlackboxDeferAdvice {
  kNone,           // fetch normally
  kDeferImages,    // image subresources wait for first paint
  kDeferHeavyMedia // images AND video/poster-class loads wait
};

BlackboxDeferAdvice BlackboxDeferAdviceForQuality(BlackboxNetQuality quality);

// ---------------------------------------------------- search-intent plan
//
// The "slow search engine becomes faster" path, honestly stated: nothing
// makes the ENGINE itself faster; what changes is WHEN its handshake
// happens. This plan is executed on omnibox focus and on explicit suggestion
// intent (arrow-key highlight / hover), so the engine origin's TCP+TLS
// handshake is already in flight before the user finishes typing.
struct BlackboxSearchIntentPlan {
  std::vector<BlackboxNetPlanItem> items;
};

class BlackboxNetAccelerator {
 public:
  explicit BlackboxNetAccelerator(BlackboxNetBudget budget = BlackboxNetBudget());

  // Feed omnibox typing. `typed_prefix` is what the user has typed; records
  // are the learned destination set (top sites + session history origins).
  // Builds (and returns) the current plan; does NOT execute it.
  std::vector<BlackboxNetPlanItem> BuildPlan(base::StringPiece typed_prefix,
                                       const std::vector<BlackboxDestinationRecord>& records,
                                       int64_t now_ms) const;

  // Execute a plan through the bound executor. The views layer calls this
  // on omnibox focus (prefetches before first keystroke matter).
  void ExecutePlan(const std::vector<BlackboxNetPlanItem>& plan,
                   BlackboxPreconnectExecutor* executor) const;

  // Search-intent warm plan (executed on omnibox focus / suggestion intent).
  // Composition, in strict priority order and quality-scaled:
  //   1. engine origin preconnect — where the user lands with near-certainty;
  //   2. highlighted suggestion's origin preconnect (explicit intent signal);
  //   3. best known destination preconnect while preconnect budget remains;
  //   4. DNS prefetch for known destinations beyond the preconnect slots
  //      (DNS is cheap; preconnected origins are skipped — DNS is implied).
  // Everything passes the speculation-safety gate; duplicates are merged.
  BlackboxSearchIntentPlan BuildSearchIntentPlan(
      const GURL& engine_origin,
      const GURL& highlighted_origin,
      const std::vector<BlackboxDestinationRecord>& records,
      BlackboxNetQuality quality,
      int64_t now_ms) const;

  // Record a committed navigation (origin updated for recency scoring).
  static BlackboxDestinationRecord RecordVisit(const BlackboxDestinationRecord& record,
                                         int64_t now_ms);

 private:
  BlackboxNetBudget budget_;
};

// True when the origin must never be touched by speculation: non-HTTPS
// origins, loopback, private-network hosts, and .local names. Speculating to
// a private-network origin both leaks intent and triggers PNA failures.
bool BlackboxNetOriginIsSpeculationSafe(const GURL& origin);

}  // namespace blackbox

#endif  // CHROME_BROWSER_BLACKBOX_BROWSER_BLACKBOX_NET_ACCELERATOR_H_
