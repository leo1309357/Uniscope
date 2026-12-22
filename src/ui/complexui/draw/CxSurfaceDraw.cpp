/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxSurfaceDraw.h"
#include "../../../gfx/Renderer2D.h"

#include "CxPixelRound.h"

#include <algorithm>
#include <initializer_list>

namespace uniscope::complexui {

LayoutRect cxFocusMarkBounds(const LayoutRect& bounds) {
    const float extent = std::min(bounds.halfWidth, bounds.halfHeight);
    const float halfWidth = std::min(0.0024f, extent * 0.12f);
    const float inset = std::min(0.010f, bounds.halfWidth * 0.27f);
    return {
        bounds.centerX - bounds.halfWidth + inset + halfWidth,
        bounds.centerY,
        halfWidth,
        bounds.halfHeight * 0.62f,
    };
}

void drawCxFocusMark(
    d2::Renderer2D& renderer,
    float aspect,
    const LayoutRect& bounds,
    const Color& color,
    float alpha) {
    const LayoutRect mark = cxFocusMarkBounds(bounds);
    cxDrawAlphaBar(renderer, aspect, mark.centerX, mark.centerY,
        mark.halfWidth, mark.halfHeight, color, alpha);
}

void drawCxHairlineRing(
    d2::Renderer2D& renderer,
    float aspect,
    const LayoutRect& bounds,
    const Color& color,
    float alpha,
    float thickness) {
    if (bounds.halfWidth <= 0.0f || bounds.halfHeight <= 0.0f || alpha <= 0.0f || thickness <= 0.0f) {
        return;
    }
    const float halfLine = std::min(thickness, std::min(bounds.halfWidth, bounds.halfHeight) * 0.5f);
    const float sideHeight = bounds.halfHeight - 2.0f * halfLine;
    for (const float direction : {-1.0f, 1.0f}) {
        cxDrawAlphaBar(renderer, aspect, bounds.centerX,
            bounds.centerY + direction * (bounds.halfHeight - halfLine),
            bounds.halfWidth, halfLine, color, alpha);
        cxDrawAlphaBar(renderer, aspect,
            bounds.centerX + direction * (bounds.halfWidth - halfLine),
            bounds.centerY, halfLine, sideHeight, color, alpha);
    }
}

void drawCxMeter(
    d2::Renderer2D& renderer,
    float aspect,
    const LayoutRect& bounds,
    float fraction,
    const CxSurface& track,
    const Color& fill,
    float trackAlpha) {
    if (bounds.halfWidth <= 0.0f || bounds.halfHeight <= 0.0f) {
        return;
    }
    const float inset = std::min(0.0022f, std::min(bounds.halfWidth, bounds.halfHeight) * 0.28f);
    cxDrawFilledBar(renderer, aspect, bounds.centerX, bounds.centerY,
        bounds.halfWidth, bounds.halfHeight, track.body, trackAlpha);
    drawCxHairlineRing(renderer, aspect, bounds, track.outline, trackAlpha, inset * 0.5f);

    const float innerHalfWidth = bounds.halfWidth - inset;
    const float fillHalfWidth = innerHalfWidth * std::clamp(fraction, 0.0f, 1.0f);
    if (fillHalfWidth > 0.0f) {
        cxDrawSolidBar(renderer, aspect, bounds.centerX - innerHalfWidth + fillHalfWidth,
            bounds.centerY, fillHalfWidth, bounds.halfHeight - inset, fill);
    }
}

void drawCxSurface(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    const LayoutRect& bounds,
    CxSurfaceRole role,
    const CxSurfaceStyle& style) {
    if (bounds.halfWidth <= 0.0f || bounds.halfHeight <= 0.0f || style.alpha <= 0.0f) {
        return;
    }

    const bool hud = role == CxSurfaceRole::HudPanel || role == CxSurfaceRole::HudInset;
    const bool inset = role == CxSurfaceRole::Inset || role == CxSurfaceRole::HudInset;
    const CxSurface& surface = hud
        ? (inset ? theme.hudWell : theme.hudPlate)
        : (inset ? theme.well : theme.plate);
    const float line = std::min(0.0014f, std::min(bounds.halfWidth, bounds.halfHeight) * 0.18f);

    if (style.shadowAlpha > 0.0f) {
        cxDrawAlphaBar(renderer, aspect, bounds.centerX, bounds.centerY - 0.007f,
            bounds.halfWidth + 0.004f, bounds.halfHeight + 0.002f,
            Color{0.0f, 0.0f, 0.0f}, style.alpha * style.shadowAlpha);
    }

    const Color body = cxLerpColor(surface.body, theme.accent, style.accentTint);
    cxDrawFilledBar(renderer, aspect, bounds.centerX, bounds.centerY,
        bounds.halfWidth, bounds.halfHeight, body, style.alpha);
    drawCxHairlineRing(renderer, aspect, bounds, surface.outline, style.alpha, line);

    if (style.emphasis > 0.0f) {
        const float halfWidth = std::min(bounds.halfWidth * 0.27f, 0.068f);
        cxDrawAlphaBar(renderer, aspect,
            bounds.centerX - bounds.halfWidth + halfWidth + line * 2.0f,
            bounds.centerY + bounds.halfHeight - line,
            halfWidth, line, theme.accent, style.alpha * style.emphasis);
    }
}

} // namespace uniscope::complexui
