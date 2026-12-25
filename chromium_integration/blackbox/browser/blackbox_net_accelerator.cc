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

}  // namespace blackbox
