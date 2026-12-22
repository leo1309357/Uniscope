/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxPanel.h"
#include "../../../gfx/Renderer2D.h"

#include "../draw/CxPanelDraw.h"
#include "../hud/CxHudDraw.h"
#include "../layout/CxResponsiveLayout.h"

namespace uniscope::complexui {

void CxPanel::render(const RenderContext& ctx) const {
    switch (style_) {
    case CxPanelStyle::Hero:
        drawCxHeroPanel(
            ctx.renderer,
            ctx.aspect,
            ctx.theme,
            bounds(),
            ctx.framebufferWidth,
            ctx.framebufferHeight);
        return;
    case CxPanelStyle::Playing:
        drawHudPlate(
            ctx.renderer,
            ctx.aspect,
            ctx.theme,
            bounds(),
            playingAlpha_);
        return;
    case CxPanelStyle::Standard:
        break;
    }
    drawCxPanel(
        ctx.renderer,
        ctx.aspect,
        ctx.theme,
        bounds());
}

bool CxPanel::hitTest(d2::Vec2 point) const {
    (void)point;
    return false;
}

} // namespace uniscope::complexui
