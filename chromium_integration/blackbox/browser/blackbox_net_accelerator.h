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
