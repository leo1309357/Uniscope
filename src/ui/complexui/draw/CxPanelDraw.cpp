/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxPanelDraw.h"
#include "../../../gfx/Renderer2D.h"

#include "CxPixelRound.h"
#include "CxSurfaceDraw.h"

#include <algorithm>

namespace uniscope::complexui {

void drawCxPanel(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    const LayoutRect& bounds) {
    CxSurfaceStyle style;
    style.shadowAlpha = 0.22f;
    drawCxSurface(renderer, aspect, theme, bounds, CxSurfaceRole::Panel, style);
}

void drawCxTranslucentPanel(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    const LayoutRect& bounds,
    float alpha,
    int /* framebufferWidth */,
    int /* framebufferHeight */) {
    CxSurfaceStyle style;
    style.alpha = std::clamp(alpha, 0.0f, 1.0f);
    style.shadowAlpha = 0.22f;
    drawCxSurface(renderer, aspect, theme, bounds, CxSurfaceRole::Panel, style);
}

void drawCxHeroPanel(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    const LayoutRect& bounds,
    int /* framebufferWidth */,
    int /* framebufferHeight */) {
    CxSurfaceStyle style;
    style.shadowAlpha = 0.30f;
    style.emphasis = 0.88f;
    drawCxSurface(renderer, aspect, theme, bounds, CxSurfaceRole::Panel, style);
}

void drawCxButtonPlate(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    const LayoutRect& bounds,
    CxButtonState state,
    float press,
    bool focused,
    float strength) {
    if (bounds.halfWidth <= 0.0f || bounds.halfHeight <= 0.0f) {
        return;
    }
    const float alpha = std::clamp(strength, 0.0f, 1.0f);
    if (state == CxButtonState::Rest && !focused) {
        const float hairline = std::min(0.0009f, bounds.halfHeight * 0.12f);
        cxDrawAlphaBar(renderer, aspect, bounds.centerX, bounds.centerY - bounds.halfHeight + hairline,
            bounds.halfWidth * 0.92f, hairline, theme.plate.outline, alpha * 0.46f);
        return;
    }

    CxSurfaceStyle style;
    style.alpha = alpha;
    const bool pressed = state == CxButtonState::Pressed;
    const float pulse = 1.0f - std::clamp(press, 0.0f, 1.0f);
    style.accentTint = pressed ? 0.17f + pulse * 0.08f : (focused ? 0.12f : 0.06f);
    drawCxSurface(renderer, aspect, theme, bounds,
        pressed ? CxSurfaceRole::Inset : CxSurfaceRole::Panel, style);
    if (focused) {
        drawCxFocusMark(renderer, aspect, bounds, theme.accent, alpha);
    }
}

void drawCxSlotCell(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    const LayoutRect& bounds,
    bool occupied,
    bool selected,
    bool hovered,
    CxSlotLayer layer) {
    const bool hud = layer == CxSlotLayer::Hud;
    const bool active = selected || hovered;
    const CxSurfaceRole role = hud
        ? (active ? CxSurfaceRole::HudPanel : CxSurfaceRole::HudInset)
        : (active || occupied ? CxSurfaceRole::Panel : CxSurfaceRole::Inset);
    CxSurfaceStyle style;
    style.alpha = hud ? (active || occupied ? 0.93f : 0.72f) : 1.0f;
    style.accentTint = selected ? 0.18f : (hovered ? 0.10f : 0.0f);
    drawCxSurface(renderer, aspect, theme, bounds, role, style);
    if (selected) {
        drawCxFocusMark(renderer, aspect, bounds, theme.accent, style.alpha);
    }
}

} // namespace uniscope::complexui
