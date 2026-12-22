/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxTypes.h"
#include "../../gfx/Renderer2D.h"

#include "CxSettings.h"
#include "layout/CxResponsiveLayout.h"

namespace uniscope::complexui {

RenderContext makeRenderContext(
    d2::Renderer2D& renderer,
    float aspect,
    const ICxSettings* settings,
    int framebufferWidth,
    int framebufferHeight) {
    return RenderContext{
        renderer,
        aspect,
        framebufferWidth,
        framebufferHeight,
        themeFor(settings != nullptr ? settings->theme() : CxThemeId::Mono),
        settings,
        CxResponsiveLayout::fromAspect(aspect)};
}

} // namespace uniscope::complexui
