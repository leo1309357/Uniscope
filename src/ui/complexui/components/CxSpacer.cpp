/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxSpacer.h"

namespace uniscope::complexui {

CxSpacer::CxSpacer(float height, float width)
    : height_(height),
      width_(width) {}

CxMeasureResult CxSpacer::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {width_, height_};
}

} // namespace uniscope::complexui
