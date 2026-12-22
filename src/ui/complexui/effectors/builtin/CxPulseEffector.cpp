/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxPulseEffector.h"

#include <cmath>

namespace uniscope::complexui {

CxPulseEffector::CxPulseEffector(float speed, float amplitude)
    : speed_(speed),
      amplitude_(amplitude) {}

void CxPulseEffector::update(CxEffectContext& ctx) {
    elapsed_ += ctx.deltaSeconds;
}

void CxPulseEffector::applyRender(const CxEffectContext& ctx, CxRenderTransform& transform) const {
    (void)ctx;
    const float pulse = 1.0f + std::sin(elapsed_ * speed_) * amplitude_;
    transform.scaleX *= pulse;
    transform.scaleY *= pulse;
}

} // namespace uniscope::complexui
