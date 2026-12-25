// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/browser/blackbox_net_accelerator.h"

#include <string>
#include <vector>

#include "testing/gtest/include/gtest/gtest.h"

namespace blackbox {
namespace {

std::vector<BlackboxDestinationRecord> Records(
    std::initializer_list<std::tuple<std::string, int, int64_t>> init) {
  std::vector<BlackboxDestinationRecord> out;
  for (const auto& [origin, visits, last_visit_days_ago_ms] : init) {
    BlackboxDestinationRecord r;
    r.origin = origin;
    r.visits = visits;
    r.last_visit_ms = last_visit_days_ago_ms;
    out.push_back(r);
  }
  return out;
}

// Recording fake executor.
class RecordingExecutor : public BlackboxPreconnectExecutor {
 public:
  void Preconnect(const GURL& origin) override {
    preconnects.push_back(origin.spec());
  }
  void DnsPrefetch(const GURL& origin) override {
    dns.push_back(origin.spec());
  }
  std::vector<std::string> preconnects;
  std::vector<std::string> dns;
};

constexpr int64_t kNow = 1'000'000'000'000LL;  // arbitrary monotonic "now"
constexpr int64_t kDay = 24LL * 60 * 60 * 1000;

}  // namespace

TEST(BlackboxNetAcceleratorTest, HttpsOnlyAndNoPrivateOrigins) {
  EXPECT_TRUE(BlackboxNetOriginIsSpeculationSafe(GURL("https://example.com/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("http://example.com/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("https://localhost:8080/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("https://127.0.0.1/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("https://10.0.0.5/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("https://192.168.1.1/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("https://172.16.0.1/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("https://172.31.5.4/")));
  EXPECT_TRUE(BlackboxNetOriginIsSpeculationSafe(GURL("https://172.32.0.1/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("https://printer.local/")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("file:///tmp/x")));
  EXPECT_FALSE(BlackboxNetOriginIsSpeculationSafe(GURL("chrome://settings/")));
}

TEST(BlackboxNetAcceleratorTest, BudgetCapsPlan) {
  BlackboxNetBudget budget;
  budget.max_preconnects = 2;
  budget.max_dns_prefetches = 3;
  BlackboxNetAccelerator accel(budget);
  const auto plan = accel.BuildPlan(
      "",
      Records({{"https://a.com/", 10, kNow},
               {"https://b.com/", 9, kNow},
               {"https://c.com/", 8, kNow},
               {"https://d.com/", 7, kNow},
               {"https://e.com/", 6, kNow},
               {"https://f.com/", 5, kNow}}),
      kNow);
  size_t pre = 0, dns = 0;
  for (const auto& item : plan) {
    (item.action == BlackboxNetAction::kPreconnect ? pre : dns)++;
  }
  EXPECT_EQ(pre, 2u);
  EXPECT_EQ(dns, 3u);
}

TEST(BlackboxNetAcceleratorTest, PrefixHitRanksAboveAmbientWarmth) {
  BlackboxNetAccelerator accel;
  // github visited once recently vs wikipedia visited 10x long ago; typed
  // prefix "git" must promote github into the preconnect budget.
  const auto plan = accel.BuildPlan(
      "git",
      Records({{"https://github.com/", 1, kNow},
               {"https://en.wikipedia.org/", 10, kNow - 5 * kDay}}),
      kNow);
  ASSERT_FALSE(plan.empty());
  EXPECT_EQ(plan[0].origin, GURL("https://github.com/"));
}

TEST(BlackboxNetAcceleratorTest, RecencyDecayDropsColdSites) {
  BlackboxNetAccelerator accel;
  const auto plan = accel.BuildPlan(
      "",
      Records({{"https://very-old.example/", 5, kNow - 20 * kDay}}),  // > 14d
      kNow);
  EXPECT_TRUE(plan.empty());
}

TEST(BlackboxNetAcceleratorTest, ExecutePlanSkipsUnsafeOrigins) {
  BlackboxNetAccelerator accel;
  RecordingExecutor exec;
  // Unsafe origin smuggled into the plan: executor must refuse it anyway.
  std::vector<BlackboxNetPlanItem> plan = {
      {GURL("https://safe.example/"), BlackboxNetAction::kPreconnect, 1.0},
      {GURL("https://192.168.0.9/"), BlackboxNetAction::kPreconnect, 0.9},
      {GURL("http://insecure.example/"), BlackboxNetAction::kDnsPrefetch, 0.8},
  };
  accel.ExecutePlan(plan, &exec);
  ASSERT_EQ(exec.preconnects.size(), 1u);
  EXPECT_EQ(exec.preconnects[0], "https://safe.example/");
  EXPECT_TRUE(exec.dns.empty());
}

TEST(BlackboxNetAcceleratorTest, DedupesAndMergesOrigins) {
  BlackboxNetAccelerator accel;
  const auto plan = accel.BuildPlan(
      "",
      Records({{"https://example.com/", 3, kNow},
               {"https://example.com/", 2, kNow - kDay}}),
      kNow);
  size_t count = 0;
  for (const auto& item : plan) {
    if (item.origin == GURL("https://example.com/")) {
      ++count;
    }
  }
  EXPECT_EQ(count, 1u);
}

TEST(BlackboxNetAcceleratorTest, RecordVisitUpdatesRecencyAndVisits) {
  BlackboxDestinationRecord r;
  r.origin = "https://example.com/";
  r.visits = 2;
  r.last_visit_ms = 100;
  const auto updated = BlackboxNetAccelerator::RecordVisit(r, kNow);
  EXPECT_EQ(updated.visits, 3);
  EXPECT_EQ(updated.last_visit_ms, kNow);
}

}  // namespace blackbox
