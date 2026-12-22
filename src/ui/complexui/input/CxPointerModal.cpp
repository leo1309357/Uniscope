/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxPointerModal.h"

#include "../CxTypes.h"
#include "CxPointer.h"
#include "../../../gfx/Renderer2D.h"

namespace uniscope::complexui {

bool cxPointerModalActive(const CxPointerModal* modal) {
    return modal != nullptr;
}

bool cxPointerModalDismissClick(const CxPointerModal& modal, const PointerInput& pointer) {
    return pointerClicked(pointer)
        && !pointerOver(modal.interactionBounds, pointer);
}

void renderCxPointerModalBackdrop(const RenderContext& ctx, const CxPointerModal& modal) {
    ctx.renderer.drawRectAlpha(
        modal.backdropBounds.centerX,
        modal.backdropBounds.centerY,
        modal.backdropBounds.halfWidth,
        modal.backdropBounds.halfHeight,
        ctx.aspect,
        ctx.theme.background.r,
        ctx.theme.background.g,
        ctx.theme.background.b,
        modal.dimAlpha);
}

} // namespace uniscope::complexui
