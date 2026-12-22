/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxMenuTextRow.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"
#include "CxMenuRow.h"

namespace uniscope::complexui {

CxMenuTextRow::CxMenuTextRow(std::string label, CxAction action, std::string hintRight)
    : label_(std::move(label)),
      hintRight_(std::move(hintRight)),
      action_(action) {}

void CxMenuTextRow::setSelected(bool selected) {
    selected_ = selected;
}

CxMeasureResult CxMenuTextRow::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {1.0f, 0.12f};
}

void CxMenuTextRow::render(const RenderContext& ctx) const {
    renderCxMenuActionRow(
        ctx,
        bounds_,
        selected_,
        label_,
        selected_ ? hintRight_ : std::string{});
}

CxUpdateResult CxMenuTextRow::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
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

CxUpdateResult CxMenuTextRow::update(CxContext& ctx) {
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
