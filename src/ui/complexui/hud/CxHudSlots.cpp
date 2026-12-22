/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution, is strictly prohibited.
 */

#include "CxHudDraw.h"
#include "../../../gfx/Renderer2D.h"
#include "CxHudSlots.h"

namespace uniscope::complexui {

void drawHudSlotRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const HudSlotSpec* slots,
    int count) {
    if (slots == nullptr || count <= 0) {
        return;
    }

    for (int index = 0; index < count; ++index) {
        const HudSlotSpec& slot = slots[index];
        const LayoutRect& cell = slot.cell;
        if (cell.halfWidth <= 0.0f || cell.halfHeight <= 0.0f) {
            continue;
        }

        drawHudSlotCell(
            renderer,
            framebufferAspect,
            theme,
            cell,
            slot.occupied,
            slot.selected,
            slot.hovered);
    }
}

} // namespace uniscope::complexui
