// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_tab_lifecycle.h"

#include <algorithm>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

namespace blackbox {
namespace {

size_t sleep_count(const BlackboxTabSweepResult& r) {
  return r.sleep_now.size();
}

BlackboxTabState Active() {
  BlackboxTabState s;
  s.idle_ms = 0;
  return s;
}

BlackboxTabState Dormant(int64_t idle_hours) {
  BlackboxTabState s;
  s.idle_ms = idle_hours * 60 * 60 * 1000;
  return s;
}

// Minute-scale dormancy for threshold tests: the standard (60 min) and
// moderate (15 min) idle thresholds are minute-scale policy constants.
BlackboxTabState DormantMinutes(int64_t idle_minutes) {
  BlackboxTabState s;
  s.idle_ms = idle_minutes * 60 * 1000;
  return s;
}

}  // namespace

TEST(BlackboxTabLifecycleTest, HardProtectionsAlwaysVeto) {
  const BlackboxTabSleepPolicy policy;

  BlackboxTabState a = Dormant(24);
  a.audible = true;
  BlackboxTabState b = Dormant(24);
  b.playing_video = true;
  BlackboxTabState c = Dormant(24);
  c.uploading = true;
  BlackboxTabState d = Dormant(24);
  d.downloading = true;
  BlackboxTabState e = Dormant(24);
  e.form_dirty = true;
  BlackboxTabState f = Dormant(24);
  f.capturing = true;
  BlackboxTabState g = Dormant(24);
  g.pinned = true;

  for (const BlackboxTabState* t : {&a, &b, &c, &d, &e, &f, &g}) {
    EXPECT_EQ(EvaluateTabSleep(*t, policy, BlackboxMemoryPressure::kCritical),
              BlackboxTabSleepDecision::kVetoProtected)
        << "tab with flag must never sleep, even at critical pressure";
  }

  const BlackboxTabSweepResult sweep =
      SweepTabsForSleep({a, b, c, d, e, f, g}, policy, BlackboxMemoryPressure::kCritical);
  EXPECT_TRUE(sweep.sleep_now.empty());
  EXPECT_EQ(sweep.vetoed, 7);
}

TEST(BlackboxTabLifecycleTest, StandardThresholdAtNoPressure) {
  const BlackboxTabSleepPolicy policy;
  EXPECT_EQ(EvaluateTabSleep(Active(), policy, BlackboxMemoryPressure::kNone),
            BlackboxTabSleepDecision::kWatch);
  EXPECT_EQ(EvaluateTabSleep(DormantMinutes(59), policy,
                             BlackboxMemoryPressure::kNone),
            BlackboxTabSleepDecision::kWatch);
  EXPECT_EQ(EvaluateTabSleep(DormantMinutes(61), policy,
                             BlackboxMemoryPressure::kNone),
            BlackboxTabSleepDecision::kSleepNow);
  EXPECT_EQ(EvaluateTabSleep(Dormant(1), policy, BlackboxMemoryPressure::kNone),
            BlackboxTabSleepDecision::kSleepNow);
}

TEST(BlackboxTabLifecycleTest, ModeratePressureLowersThreshold) {
  const BlackboxTabSleepPolicy policy;
  EXPECT_EQ(
      EvaluateTabSleep(DormantMinutes(16), policy, BlackboxMemoryPressure::kModerate),
      BlackboxTabSleepDecision::kSleepNow);
  EXPECT_EQ(
      EvaluateTabSleep(DormantMinutes(10), policy, BlackboxMemoryPressure::kModerate),
      BlackboxTabSleepDecision::kWatch);
}

TEST(BlackboxTabLifecycleTest, CriticalPressureProtectsMostRecentlyUsed) {
  BlackboxTabSleepPolicy policy;
  // Fraction cap is tested separately; disabled here so this test pins the
  // MRU contract alone. With the default 60% cap the sweep stops at
  // min(10 - 3, 60% * 10) = 6 sleeps — the cap correctly wins.
  policy.max_sleep_fraction_pct = 100;
  // 10 eligible tabs, MRU protection = 3: the 3 freshest survive.
  std::vector<BlackboxTabState> tabs;
  int64_t id = 1;
  for (int hours : {50, 40, 30, 20, 10, 5, 2, 1, 0, 0}) {
    BlackboxTabState s = Dormant(hours);
    s.tab_id = id++;
    tabs.push_back(s);
  }
  const BlackboxTabSweepResult sweep =
      SweepTabsForSleep(tabs, policy, BlackboxMemoryPressure::kCritical);
  EXPECT_EQ(sleep_count(sweep), 7u);
  for (int64_t protected_id : {8, 9, 10}) {
    EXPECT_EQ(std::count(sweep.sleep_now.begin(), sweep.sleep_now.end(),
                         protected_id),
              0)
        << "MRU tab " << protected_id << " must be protected";
  }
  EXPECT_TRUE(std::count(sweep.sleep_now.begin(), sweep.sleep_now.end(), 1));
}

TEST(BlackboxTabLifecycleTest, FractionCapPreventsMassSleep) {
  BlackboxTabSleepPolicy policy;
  policy.max_sleep_fraction_pct = 50;
  std::vector<BlackboxTabState> tabs;
  for (int64_t i = 0; i < 10; ++i) {
    tabs.push_back(Dormant(24));
    tabs.back().tab_id = i + 1;
  }
  const BlackboxTabSweepResult sweep =
      SweepTabsForSleep(tabs, policy, BlackboxMemoryPressure::kNone);
  EXPECT_EQ(sleep_count(sweep), 5u);  // 10 eligible * 50%
}

TEST(BlackboxTabLifecycleTest, SweepIsDeterministic) {
  const BlackboxTabSleepPolicy policy;
  std::vector<BlackboxTabState> tabs;
  for (int64_t i = 0; i < 8; ++i) {
    BlackboxTabState s = Dormant(10 + (i % 3));
    s.tab_id = (i * 7) % 8 + 1;  // shuffled ids
    tabs.push_back(s);
  }
  const auto a = SweepTabsForSleep(tabs, policy, BlackboxMemoryPressure::kModerate);
  const auto b = SweepTabsForSleep(tabs, policy, BlackboxMemoryPressure::kModerate);
  EXPECT_EQ(a.sleep_now, b.sleep_now);
}

TEST(BlackboxTabLifecycleTest, LongestIdleSleepsFirst) {
  const BlackboxTabSleepPolicy policy;
  BlackboxTabState fresh = Dormant(0);
  fresh.tab_id = 1;
  BlackboxTabState stale = Dormant(100);
  stale.tab_id = 2;
  const auto sweep =
      SweepTabsForSleep({fresh, stale}, policy, BlackboxMemoryPressure::kNone);
  ASSERT_EQ(sleep_count(sweep), 1u);
  EXPECT_EQ(sweep.sleep_now[0], 2);
}

}  // namespace blackbox
