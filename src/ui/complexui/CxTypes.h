/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_CX_TYPES_H
#define UNISCOPE_COMPLEXUI_CX_TYPES_H

#include "CxLayoutRect.h"
#include "layout/CxResponsiveLayout.h"
#include "theme/CxTheme.h"

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}



namespace uniscope::complexui {

struct RenderContext {
    d2::Renderer2D& renderer;
    float aspect = 1.0f;
    int framebufferWidth = 0;
    int framebufferHeight = 0;
    Theme theme{};
    const ICxSettings* settings = nullptr;
    CxResponsiveLayout layout = CxResponsiveLayout::fromAspect(1.0f);
};

enum class CxUpdateResult {
    None,
    Consumed,
    Close
};

RenderContext makeRenderContext(
    d2::Renderer2D& renderer,
    float aspect,
    const ICxSettings* settings,
    int framebufferWidth = 0,
    int framebufferHeight = 0);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
