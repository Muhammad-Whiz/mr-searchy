// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_net_accelerator.h"

#include <algorithm>
#include <cmath>

#include "base/strings/string_number_conversions.h"
#include "base/strings/string_split.h"
#include "base/strings/string_util.h"

namespace blackbox {

namespace {

// Score weights (sum 1.0). Frequency says how much the user cares; recency
// says how relevant it still is; prefix match says how likely THIS keystroke
// stream leads there.
constexpr double kWFrequency = 0.5;
constexpr double kWRecency = 0.3;
constexpr double kWPrefix = 0.2;

// Exponential recency decay with a 7-day half-life.
constexpr double kRecencyHalfLifeDays = 7.0;

bool HostIsPrivateOrLoopback(const std::string& host) {
  if (host.empty()) {
    return true;
  }
  if (host == "localhost" || base::EndsWith(host, ".localhost", true) ||
      base::EndsWith(host, ".local", true)) {
    return true;
  }
  // IPv6 loopback/link-local brackets are excluded by scheme/host checks in
  // BlackboxNetOriginIsSpeculationSafe; here we catch the common IPv4 literals.
  static const char* const kPrivatePrefixes[] = {
      "127.", "10.", "192.168.", "169.254.", "0."};
  for (const char* prefix : kPrivatePrefixes) {
    if (base::StartsWith(host, prefix, true)) {
      return true;
    }
  }
  if (base::StartsWith(host, "172.", true)) {
    // 172.16.0.0/12: second octet in [16, 31].
    std::vector<std::string> parts = base::SplitString(
        host, ".", base::TRIM_WHITESPACE, base::SPLIT_WANT_NONEMPTY);
    if (parts.size() >= 2) {
      int octet = -1;
      if (base::StringToInt(parts[1], &octet) && octet >= 16 && octet <= 31) {
        return true;
      }
    }
  }
  return false;
}

double PrefixMatchScore(const std::string& origin, base::StringPiece prefix) {
  if (prefix.empty()) {
    return 0.0;
  }
  const std::string p(prefix);
  // Host contains the typed prefix (user typed "git" while github.com is
  // known) — substring on host, case-insensitive.
  const std::string lower_origin = base::ToLowerASCII(origin);
  const std::string lower_prefix = base::ToLowerASCII(p);
  if (lower_origin.find(lower_prefix) != std::string::npos) {
    // Longer prefix match = stronger signal, saturating quickly.
    const double ratio =
        static_cast<double>(lower_prefix.size()) /
        std::max<size_t>(1, lower_origin.size());
    return 0.5 + 0.5 * std::min(1.0, ratio * 8.0);
  }
  return 0.0;
}

}  // namespace

bool BlackboxNetOriginIsSpeculationSafe(const GURL& origin) {
  if (!origin.is_valid() || !origin.SchemeIsHTTPOrHTTPS()) {
    return false;
  }
  if (!origin.SchemeIs("https")) {
    // Speculative connections must not downgrade or waste budget on insecure
    // origins; they are also the minority of real traffic.
    return false;
  }
  return !HostIsPrivateOrLoopback(origin.host());
}

BlackboxNetAccelerator::BlackboxNetAccelerator(BlackboxNetBudget budget)
    : budget_(budget) {}

std::vector<BlackboxNetPlanItem> BlackboxNetAccelerator::BuildPlan(
    base::StringPiece typed_prefix,
    const std::vector<BlackboxDestinationRecord>& records,
    int64_t now_ms) const {
  // 1. normalize: dedupe by origin, merge visits, keep newest recency.
  std::vector<BlackboxDestinationRecord> merged;
  for (const BlackboxDestinationRecord& r : records) {
    GURL origin(r.origin);
    if (!BlackboxNetOriginIsSpeculationSafe(origin)) {
      continue;
    }
    BlackboxDestinationRecord copy = r;
    copy.origin = origin.GetOrigin().spec();
    bool found = false;
    for (BlackboxDestinationRecord& m : merged) {
      if (m.origin == copy.origin) {
        m.visits += copy.visits;
        m.last_visit_ms = std::max(m.last_visit_ms, copy.last_visit_ms);
        found = true;
        break;
      }
    }
    if (!found) {
      merged.push_back(copy);
    }
  }

  // 2. score.
  const int64_t window = budget_.recency_window_ms;
  std::vector<BlackboxNetPlanItem> scored;
  for (const BlackboxDestinationRecord& r : merged) {
    if (now_ms - r.last_visit_ms > window) {
      continue;
    }
    const int max_visits =
        std::max_element(merged.begin(), merged.end(),
                         [](const BlackboxDestinationRecord& a,
                            const BlackboxDestinationRecord& b) {
                           return a.visits < b.visits;
                         })
            ->visits;
    const double freq = max_visits > 0
                            ? static_cast<double>(r.visits) / max_visits
                            : 0.0;
    const double age_days =
        std::max(0.0, (now_ms - r.last_visit_ms) / (24.0 * 60 * 60 * 1000));
    const double recency =
        std::pow(0.5, age_days / kRecencyHalfLifeDays);
    const double prefix = PrefixMatchScore(r.origin, typed_prefix);
    // A prefix hit is navigation intent NOW: it multiplies the whole score so
    // typing dominates ambient history warmth (mirrors blackbox-net-accel's
    // INTENT_BOOST; the two policies stay in lockstep via their test suites).
    double score =
        kWFrequency * freq + kWRecency * recency + kWPrefix * prefix;
    if (prefix > 0.0) {
      score *= 3.0;
    }
    if (score <= 0.0) {
      continue;
    }
    scored.push_back({GURL(r.origin), BlackboxNetAction::kPreconnect, score});
  }

  std::sort(scored.begin(), scored.end(),
            [](const BlackboxNetPlanItem& a, const BlackboxNetPlanItem& b) {
              if (a.score != b.score) {
                return a.score > b.score;
              }
              return a.origin.spec() < b.origin.spec();
            });

  // 3. budget: top N preconnect, next M as DNS-only.
  std::vector<BlackboxNetPlanItem> plan;
  size_t preconnect = 0;
  size_t dns = 0;
  for (BlackboxNetPlanItem& item : scored) {
    if (preconnect < budget_.max_preconnects) {
      plan.push_back(item);
      ++preconnect;
      continue;
    }
    if (dns < budget_.max_dns_prefetches) {
      item.action = BlackboxNetAction::kDnsPrefetch;
      plan.push_back(item);
      ++dns;
    }
  }
  return plan;
}

void BlackboxNetAccelerator::ExecutePlan(const std::vector<BlackboxNetPlanItem>& plan,
                                   BlackboxPreconnectExecutor* executor) const {
  if (!executor) {
    return;
  }
  for (const BlackboxNetPlanItem& item : plan) {
    if (!BlackboxNetOriginIsSpeculationSafe(item.origin)) {
      continue;  // defense in depth: never execute against unsafe origins
    }
    switch (item.action) {
      case BlackboxNetAction::kPreconnect:
        executor->Preconnect(item.origin);
        break;
      case BlackboxNetAction::kDnsPrefetch:
        executor->DnsPrefetch(item.origin);
        break;
    }
  }
}

BlackboxDestinationRecord BlackboxNetAccelerator::RecordVisit(
    const BlackboxDestinationRecord& record,
    int64_t now_ms) {
  BlackboxDestinationRecord out = record;
  out.visits += 1;
  out.last_visit_ms = now_ms;
  return out;
}


// ------------------------------------------------- quality profile

BlackboxNetQuality BlackboxClassifyNetQuality(int64_t rtt_ms, int downlink_kbps) {
  if (rtt_ms <= 0 || downlink_kbps <= 0) {
    return BlackboxNetQuality::kUnknown;
  }
  // Thresholds anchored on the Network Quality Estimator's coarse buckets:
  //   fast        = sub-250 ms RTT AND >= 2 Mbps
  //   constrained = sub-800 ms RTT AND >= 150 kbps
  //   slow        = anything worse on either axis
  // Either axis failing is enough: a 10 Mbps link with 1.5 s RTT is still a
  // slow *browsing* experience (navigation latency is RTT-dominated).
  if (rtt_ms <= 250 && downlink_kbps >= 2000) {
    return BlackboxNetQuality::kFast;
  }
  if (rtt_ms <= 800 && downlink_kbps >= 150) {
    return BlackboxNetQuality::kConstrained;
  }
  return BlackboxNetQuality::kSlow;
}

BlackboxNetBudget BlackboxNetBudgetForQuality(BlackboxNetQuality quality) {
  switch (quality) {
    case BlackboxNetQuality::kFast:
    case BlackboxNetQuality::kUnknown:
      // Defaults: polite but roomy. Unknown behaves as fast — under-warming
      // on fast links costs the user latency; over-warming on fast links
      // costs little.
      return BlackboxNetBudget{3, 8};
    case BlackboxNetQuality::kConstrained:
      // Handshakes cost more here; the best destination still warms.
      return BlackboxNetBudget{2, 6};
    case BlackboxNetQuality::kSlow:
      // One preconnect, kept for the near-certain target (engine origin).
      // DNS prefetch shrinks less than preconnects: a DNS lookup is a
      // single small packet, preconnect is several round trips.
      return BlackboxNetBudget{1, 4};
  }
  return BlackboxNetBudget{3, 8};
}

BlackboxDeferAdvice BlackboxDeferAdviceForQuality(BlackboxNetQuality quality) {
  switch (quality) {
    case BlackboxNetQuality::kFast:
    case BlackboxNetQuality::kUnknown:
      return BlackboxDeferAdvice::kNone;
    case BlackboxNetQuality::kConstrained:
      // First paint beats images: images wait behind text/CSS/HTML.
      return BlackboxDeferAdvice::kDeferImages;
    case BlackboxNetQuality::kSlow:
      // Images AND heavy media wait; the user is here for the text.
      return BlackboxDeferAdvice::kDeferHeavyMedia;
  }
  return BlackboxDeferAdvice::kNone;
}

// ------------------------------------------------- search-intent plan

namespace {

// Best known destination by frequency x recency (no prefix term — the
// intent plan has no keystrokes yet). Same merge/normalize as BuildPlan.
std::string TopKnownOrigin(const std::vector<BlackboxDestinationRecord>& records,
                           int64_t now_ms) {
  std::string best_origin;
  double best_score = 0.0;
  for (const BlackboxDestinationRecord& r : records) {
    GURL origin(r.origin);
    if (!BlackboxNetOriginIsSpeculationSafe(origin)) {
      continue;
    }
    const int64_t age_ms = now_ms > r.last_visit_ms ? now_ms - r.last_visit_ms : 0;
    const double age_days = static_cast<double>(age_ms) / (24.0 * 60 * 60 * 1000);
    const double recency = std::pow(0.5, age_days / kRecencyHalfLifeDays);
    const double score = kWFrequency * std::min(1.0, static_cast<double>(r.visits) / 10.0) +
                         kWRecency * recency;
    if (score > best_score) {
      best_score = score;
      best_origin = origin.GetOrigin().spec();
    }
  }
  return best_origin;
}

}  // namespace

BlackboxSearchIntentPlan BlackboxNetAccelerator::BuildSearchIntentPlan(
    const GURL& engine_origin,
    const GURL& highlighted_origin,
    const std::vector<BlackboxDestinationRecord>& records,
    BlackboxNetQuality quality,
    int64_t now_ms) const {
  const BlackboxNetBudget budget = BlackboxNetBudgetForQuality(quality);
  BlackboxSearchIntentPlan plan;

  auto push_preconnect = [&](const GURL& origin) {
    const GURL normalized = origin.GetOrigin();
    if (!BlackboxNetOriginIsSpeculationSafe(normalized)) {
      return false;
    }
    for (const BlackboxNetPlanItem& item : plan.items) {
      if (item.origin == normalized) {
        return false;  // dedupe: already in the plan
      }
    }
    if (plan.items.size() >= budget.max_preconnects) {
      return false;
    }
    plan.items.push_back({normalized, BlackboxNetAction::kPreconnect,
                          1.0 - static_cast<double>(plan.items.size()) * 0.1});
    return true;
  };
  auto push_dns = [&](const GURL& origin) {
    const GURL normalized = origin.GetOrigin();
    if (!BlackboxNetOriginIsSpeculationSafe(normalized)) {
      return;
    }
    // Preconnect implies DNS; only warm bare lookups for origins that are
    // NOT already preconnected.
    for (const BlackboxNetPlanItem& item : plan.items) {
      if (item.origin == normalized) {
        return;
      }
    }
    if (plan.items.size() >=
        budget.max_preconnects + budget.max_dns_prefetches) {
      return;
    }
    plan.items.push_back({normalized, BlackboxNetAction::kDnsPrefetch,
                          0.5 - static_cast<double>(plan.items.size()) * 0.05});
  };

  // 1. The engine origin: highest-value warm target, always first.
  push_preconnect(engine_origin);
  // 2. The highlighted suggestion (explicit intent: arrow-key / hover).
  push_preconnect(highlighted_origin);
  // 3. Best known destination while preconnect slots remain.
  const std::string top = TopKnownOrigin(records, now_ms);
  if (!top.empty()) {
    push_preconnect(GURL(top));
  }
  // 4. DNS for the intent targets that did not fit the preconnect slots;
  //    the dedupe inside push_dns skips anything already preconnected
  //    (preconnect implies DNS) and anything not speculation-safe.
  push_dns(highlighted_origin);
  if (!top.empty()) {
    push_dns(GURL(top));
  }

  return plan;
}

}  // namespace blackbox
