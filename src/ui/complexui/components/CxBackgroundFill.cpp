/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxBackgroundFill.h"

#include "../draw/CxBackgroundLayerDraw.h"

namespace uniscope::complexui {

void CxBackgroundFill::render(const RenderContext& ctx) const {
    drawCxBackgroundLayer(ctx);
}

bool CxBackgroundFill::hitTest(d2::Vec2 point) const {
    (void)point;
    return false;
}

} // namespace uniscope::complexui
