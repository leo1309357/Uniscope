/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxBadge.h"

#include "../../../gfx/Renderer2D.h"

namespace uniscope::complexui {

CxBadge::CxBadge(std::string text)
    : text_(std::move(text)) {}

CxMeasureResult CxBadge::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {0.08f + static_cast<float>(text_.size()) * 0.01f, 0.028f};
}

void CxBadge::render(const RenderContext& ctx) const {
    ctx.renderer.drawRect(
        bounds().centerX,
        bounds().centerY,
        bounds().halfWidth,
        bounds().halfHeight,
        ctx.aspect,
        ctx.theme.accent.r,
        ctx.theme.accent.g,
        ctx.theme.accent.b);
    ctx.renderer.drawText(
        text_.c_str(),
        bounds().centerX,
        bounds().centerY,
        0.75f,
        ctx.aspect,
        ctx.theme.textOnAccent.r,
        ctx.theme.textOnAccent.g,
        ctx.theme.textOnAccent.b);
}

} // namespace uniscope::complexui
