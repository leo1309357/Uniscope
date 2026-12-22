/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxWindow.h"

#include "../draw/CxPanelDraw.h"
#include "../layout/CxResponsiveLayout.h"
#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

namespace uniscope::complexui {

CxWindow::CxWindow(std::string title)
    : title_(std::move(title)) {}

void CxWindow::setTitle(std::string title) {
    title_ = std::move(title);
}

CxMeasureResult CxWindow::measure(const MeasureContext& ctx) const {
    CxMeasureResult result = CxSlotContainer::measure(ctx);
    result.height += 0.08f;
    return result;
}

void CxWindow::layout(const LayoutContext& ctx, const LayoutRect& bounds) {
    LayoutRect inner = bounds;
    inner.centerY -= 0.02f;
    inner.halfHeight = std::max(0.0f, bounds.halfHeight - 0.04f);
    CxSlotContainer::layout(ctx, inner);
}

void CxWindow::render(const RenderContext& ctx) const {
    drawCxPanel(ctx.renderer, ctx.aspect, ctx.theme, bounds());
    if (!title_.empty()) {
        const FittedText fitted = fitCxCenteredText(
            ctx.renderer,
            title_,
            bounds().centerY + bounds().halfHeight - 0.03f,
            0.9f,
            bounds().halfWidth * 1.6f);
        ctx.renderer.drawText(
            title_.c_str(),
            bounds().centerX - fitted.width * 0.5f,
            fitted.lineTopY,
            fitted.scale,
            ctx.aspect,
            ctx.theme.textPrimary.r,
            ctx.theme.textPrimary.g,
            ctx.theme.textPrimary.b);
    }
    CxSlotContainer::render(ctx);
}

} // namespace uniscope::complexui
