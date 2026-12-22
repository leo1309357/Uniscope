/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxMenuDualTextRow.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"
#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"
#include "CxMenuRow.h"

namespace uniscope::complexui {

CxMenuDualTextRow::CxMenuDualTextRow(
    std::string primary,
    std::string secondary,
    CxAction action,
    std::string hintRight)
    : primary_(std::move(primary)),
      secondary_(std::move(secondary)),
      hintRight_(std::move(hintRight)),
      action_(action) {}

void CxMenuDualTextRow::setSelected(bool selected) {
    selected_ = selected;
}

CxMeasureResult CxMenuDualTextRow::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {1.0f, 0.12f};
}

void CxMenuDualTextRow::render(const RenderContext& ctx) const {
    renderCxMenuDualRow(ctx, bounds_, selected_, primary_, secondary_);

    if (selected_ && !hintRight_.empty()) {
        const float hintAnchor = bounds_.centerX + bounds_.halfWidth - 0.045f;
        drawCxTextInWidth(
            ctx,
            hintRight_,
            hintAnchor,
            bounds_.centerY,
            0.010f,
            bounds_.halfWidth * 0.50f,
            d2::TextAlign::Right,
            ctx.theme.accent);
    }
}

CxUpdateResult CxMenuDualTextRow::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (action_.kind == CxActionKind::None || !pointerOver(bounds, ctx.input->pointer)) {
        return CxUpdateResult::None;
    }

    if (ctx.input->pointer.leftPressed) {
        postAction(action_);
        playCxUi(ctx, CxFeedback::Confirm);
        return CxUpdateResult::Consumed;
    }

    return CxUpdateResult::None;
}

CxUpdateResult CxMenuDualTextRow::update(CxContext& ctx) {
    if (!selected_ || action_.kind == CxActionKind::None) {
        return CxUpdateResult::None;
    }

    if (ctx.input->confirm) {
        postAction(action_);
        playCxUi(ctx, CxFeedback::Confirm);
        return CxUpdateResult::Consumed;
    }

    return CxUpdateResult::None;
}

} // namespace uniscope::complexui
