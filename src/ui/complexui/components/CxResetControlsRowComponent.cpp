/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxResetControlsRowComponent.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"
#include "CxMenuRow.h"

namespace uniscope::complexui {

CxMeasureResult CxResetControlsRowComponent::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {0.72f, 0.055f};
}

void CxResetControlsRowComponent::render(const RenderContext& ctx) const {
    renderCxMenuActionRow(ctx, bounds_, selected_, "RESET TO DEFAULT");
}

CxUpdateResult CxResetControlsRowComponent::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (pointerOver(bounds, ctx.input->pointer) && ctx.input->pointer.leftPressed) {
        if (ctx.settings != nullptr) {
            ctx.settings->resetControls();
        }
        playCxUi(ctx, CxFeedback::Confirm);
        return CxUpdateResult::Consumed;
    }
    return CxUpdateResult::None;
}

CxUpdateResult CxResetControlsRowComponent::update(CxContext& ctx) {
    if (!selected_) {
        return CxUpdateResult::None;
    }
    if (ctx.input->confirm) {
        if (ctx.settings != nullptr) {
            ctx.settings->resetControls();
        }
        playCxUi(ctx, CxFeedback::Confirm);
        return CxUpdateResult::Consumed;
    }
    return CxUpdateResult::None;
}

} // namespace uniscope::complexui
