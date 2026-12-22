/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxFadeEffector.h"

#include <algorithm>

namespace uniscope::complexui {

CxFadeEffector::CxFadeEffector(float duration, float fromAlpha, float toAlpha)
    : duration_(std::max(0.001f, duration)),
      fromAlpha_(fromAlpha),
      toAlpha_(toAlpha) {}

void CxFadeEffector::update(CxEffectContext& ctx) {
    elapsed_ += ctx.deltaSeconds;
}

void CxFadeEffector::applyRender(const CxEffectContext& ctx, CxRenderTransform& transform) const {
    (void)ctx;
    const float t = std::clamp(elapsed_ / duration_, 0.0f, 1.0f);
    transform.alpha *= fromAlpha_ + (toAlpha_ - fromAlpha_) * t;
}

} // namespace uniscope::complexui
