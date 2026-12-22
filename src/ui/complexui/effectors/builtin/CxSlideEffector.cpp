/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxSlideEffector.h"

#include <algorithm>

namespace uniscope::complexui {

CxSlideEffector::CxSlideEffector(float duration, float fromX, float fromY, float toX, float toY)
    : duration_(std::max(0.001f, duration)),
      fromX_(fromX),
      fromY_(fromY),
      toX_(toX),
      toY_(toY) {}

void CxSlideEffector::update(CxEffectContext& ctx) {
    elapsed_ += ctx.deltaSeconds;
}

void CxSlideEffector::applyRender(const CxEffectContext& ctx, CxRenderTransform& transform) const {
    (void)ctx;
    const float t = std::clamp(elapsed_ / duration_, 0.0f, 1.0f);
    transform.offsetX += fromX_ + (toX_ - fromX_) * t;
    transform.offsetY += fromY_ + (toY_ - fromY_) * t;
}

} // namespace uniscope::complexui
