/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxPointer.h"

#include "../CxContext.h"
#include "../collision/CxCollisionShape.h"
#include "../CxSettings.h"

namespace uniscope::complexui {

d2::Vec2 screenToUiNorm(
    double cursorX,
    double cursorY,
    int framebufferWidth,
    int framebufferHeight,
    float aspect) {
    if (framebufferWidth <= 0 || framebufferHeight <= 0) {
        return {};
    }

    const float normalizedX = static_cast<float>((cursorX / static_cast<double>(framebufferWidth)) * 2.0 - 1.0);
    const float normalizedY = static_cast<float>(1.0 - (cursorY / static_cast<double>(framebufferHeight)) * 2.0);
    return {normalizedX * aspect, normalizedY};
}

bool pointerOver(const LayoutRect& rect, const PointerInput& pointer) {
    return pointer.valid && layoutRectContains(rect, {pointer.x, pointer.y});
}

bool pointerOver(const LayoutRect& rect, float x, float y) {
    return layoutRectContains(rect, {x, y});
}

bool pointerClicked(const PointerInput& pointer) {
    return pointer.valid && pointer.leftPressed;
}

bool pointerRightClicked(const PointerInput& pointer) {
    return pointer.valid && pointer.rightPressed;
}

int findTopmostHitIndex(const LayoutRect* bounds, int count, const PointerInput& pointer) {
    if (!pointer.valid || bounds == nullptr || count <= 0) {
        return -1;
    }

    for (int i = count - 1; i >= 0; --i) {
        if (pointerOver(bounds[i], pointer)) {
            return i;
        }
    }
    return -1;
}

int menuScrollDirection(const CxContext& ctx) {
    if (ctx.input->pointer.scrollY == 0.0f) {
        return 0;
    }

    int direction = ctx.input->pointer.scrollY > 0.0f ? -1 : 1;
    if (ctx.settings != nullptr && ctx.settings->invertMenuScroll()) {
        direction = -direction;
    }
    return direction;
}

} // namespace uniscope::complexui
