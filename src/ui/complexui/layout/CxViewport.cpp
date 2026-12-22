/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxViewport.h"

#include "../hud/CxHudLayout.h"
#include "uniscope/d2/Geometry.h"
#include "../CxInput.h"

namespace uniscope::complexui {

LayoutRect CxViewport::gameplayRect(float framebufferAspect) {
    const float left = -framebufferAspect + hudSideThickness(framebufferAspect);
    const float right = framebufferAspect - hudSideThickness(framebufferAspect);
    const float bottom = -1.0f + hudBottomThickness(framebufferAspect);
    const float top = 1.0f - hudTopThickness(framebufferAspect);
    return {
        (left + right) * 0.5f,
        (bottom + top) * 0.5f,
        (right - left) * 0.5f,
        (top - bottom) * 0.5f};
}

d2::Rect CxViewport::gameplayViewport(float framebufferAspect) {
    const float left = -framebufferAspect + hudSideThickness(framebufferAspect);
    const float right = framebufferAspect - hudSideThickness(framebufferAspect);
    const float bottom = -1.0f + hudBottomThickness(framebufferAspect);
    const float top = 1.0f - hudTopThickness(framebufferAspect);
    return {{left, bottom}, {right, top}};
}

} // namespace uniscope::complexui
