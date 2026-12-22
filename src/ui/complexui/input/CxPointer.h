/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_INPUT_CX_POINTER_H
#define UNISCOPE_COMPLEXUI_INPUT_CX_POINTER_H

#include "uniscope/d2/Geometry.h"
#include "../CxInput.h"
#include "../CxTypes.h"

namespace uniscope::complexui {

struct CxContext;

d2::Vec2 screenToUiNorm(
    double cursorX,
    double cursorY,
    int framebufferWidth,
    int framebufferHeight,
    float aspect);

bool pointerOver(const LayoutRect& rect, const PointerInput& pointer);
bool pointerOver(const LayoutRect& rect, float x, float y);
bool pointerClicked(const PointerInput& pointer);
bool pointerRightClicked(const PointerInput& pointer);

int findTopmostHitIndex(const LayoutRect* bounds, int count, const PointerInput& pointer);
int menuScrollDirection(const CxContext& ctx);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
