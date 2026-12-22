/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxSeparator.h"

#include "../../../gfx/Renderer2D.h"

namespace uniscope::complexui {

CxMeasureResult CxSeparator::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {1.0f, 0.012f};
}

void CxSeparator::render(const RenderContext& ctx) const {
    // Comment translated to English.
    // Comment translated to English.
    const float groove = 0.0018f;
    const float highlight = 0.0009f;
    ctx.renderer.drawRectAlpha(
        bounds().centerX,
        bounds().centerY + groove * 0.5f,
        bounds().halfWidth,
        groove,
        ctx.aspect,
        ctx.theme.plate.edgeDark.r,
        ctx.theme.plate.edgeDark.g,
        ctx.theme.plate.edgeDark.b,
        0.70f);
    ctx.renderer.drawRectAlpha(
        bounds().centerX,
        bounds().centerY - groove * 0.5f - highlight,
        bounds().halfWidth,
        highlight,
        ctx.aspect,
        ctx.theme.plate.edgeLight.r,
        ctx.theme.plate.edgeLight.g,
        ctx.theme.plate.edgeLight.b,
        0.34f);
}

} // namespace uniscope::complexui
