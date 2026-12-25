// Copyright 2026 The Blackbox Authors. All rights reserved.
// Use of this source code is governed by the proprietary product license.

#include "chrome/browser/blackbox/ui/blackbox_motion.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace blackbox {

TEST(BlackboxMotionTest, InteractiveTokensStayUnder250ms) {
  // Responsiveness rule: nothing a user waits on a control for may exceed
  // 250 ms. The loading pulse is a status animation, not an interaction
  // blocker, and is exempt by design.
  EXPECT_LE(ResolveMotion(BlackboxMotionToken::kFast, kMotionFlagNone).duration_ms,
            250);
  EXPECT_LE(
      ResolveMotion(BlackboxMotionToken::kStandard, kMotionFlagNone).duration_ms,
      250);
  EXPECT_LE(
      ResolveMotion(BlackboxMotionToken::kEmphasized, kMotionFlagNone).duration_ms,
      250);
  EXPECT_LE(
      ResolveMotion(BlackboxMotionToken::kTabRipple, kMotionFlagNone).duration_ms,
      250);
  EXPECT_LE(
      ResolveMotion(BlackboxMotionToken::kPanelReveal, kMotionFlagNone).duration_ms,
      250);
  EXPECT_LE(ResolveMotion(BlackboxMotionToken::kThemeTransition, kMotionFlagNone)
                .duration_ms,
            250);
}

TEST(BlackboxMotionTest, ReducedMotionCollapsesToInstantCut) {
  const uint32_t flags = kMotionReduced;
  for (int t = 0; t <= static_cast<int>(BlackboxMotionToken::kThemeTransition); ++t) {
    const BlackboxMotionSpec spec =
        ResolveMotion(static_cast<BlackboxMotionToken>(t), flags);
    EXPECT_EQ(spec.duration_ms, 0) << "token " << t;
    EXPECT_TRUE(spec.is_instant_cut) << "token " << t;
    EXPECT_FALSE(spec.degrades_without_gpu) << "token " << t;
  }
}

TEST(BlackboxMotionTest, NoGpuDegradesOnlyBlurClassTokens) {
  const BlackboxMotionSpec panel =
      ResolveMotion(BlackboxMotionToken::kPanelReveal, kMotionNoGpu);
  EXPECT_FALSE(panel.is_instant_cut);
  EXPECT_EQ(panel.curve, BlackboxMotionCurve::kLinear);

  const BlackboxMotionSpec ripple =
      ResolveMotion(BlackboxMotionToken::kTabRipple, kMotionNoGpu);
  EXPECT_EQ(ripple.curve, BlackboxMotionCurve::kDecelerate);  // untouched
  EXPECT_FALSE(ripple.is_instant_cut);
}

TEST(BlackboxMotionTest, FullCapabilityPreservesCurves) {
  const BlackboxMotionSpec panel =
      ResolveMotion(BlackboxMotionToken::kPanelReveal, kMotionFlagNone);
  EXPECT_EQ(panel.curve, BlackboxMotionCurve::kStandard);
  EXPECT_TRUE(panel.degrades_without_gpu);  // metadata, not applied

  const BlackboxMotionSpec emphasized =
      ResolveMotion(BlackboxMotionToken::kEmphasized, kMotionFlagNone);
  EXPECT_EQ(emphasized.curve, BlackboxMotionCurve::kEmphasized);
}

TEST(BlackboxMotionTest, ReducedMotionBeatsNoGpu) {
  const BlackboxMotionSpec spec =
      ResolveMotion(BlackboxMotionToken::kPanelReveal, kMotionReduced | kMotionNoGpu);
  EXPECT_EQ(spec.duration_ms, 0);
  EXPECT_TRUE(spec.is_instant_cut);
}

}  // namespace blackbox
