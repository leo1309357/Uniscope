/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_SURFACE_DRAW_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_SURFACE_DRAW_H

#include "../CxLayoutRect.h"
#include "../theme/CxTheme.h"

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

enum class CxSurfaceRole {
    Panel,
    Inset,
    HudPanel,
    HudInset,
};

struct CxSurfaceStyle {
    float alpha = 1.0f;
    float accentTint = 0.0f;
    float shadowAlpha = 0.0f;
    float emphasis = 0.0f;
};

void drawCxSurface(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    const LayoutRect& bounds,
    CxSurfaceRole role,
    const CxSurfaceStyle& style = {});

void drawCxHairlineRing(
    d2::Renderer2D& renderer,
    float aspect,
    const LayoutRect& bounds,
    const Color& color,
    float alpha,
    float thickness);

void drawCxMeter(
    d2::Renderer2D& renderer,
    float aspect,
    const LayoutRect& bounds,
    float fraction,
    const CxSurface& track,
    const Color& fill,
    float trackAlpha = 1.0f);

// Local bounds can also be transformed with a screen's animated surface.
LayoutRect cxFocusMarkBounds(const LayoutRect& bounds);
void drawCxFocusMark(
    d2::Renderer2D& renderer,
    float aspect,
    const LayoutRect& bounds,
    const Color& color,
    float alpha);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
