/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxArchiveNameRow.h"

#include "../input/CxPointer.h"
#include "../text/CxText.h"
#include "CxMenuRow.h"
#include "../../../gfx/Renderer2D.h"

#include <optional>

namespace uniscope::complexui {

CxArchiveNameRow::CxArchiveNameRow(std::string label, std::string value)
    : label_(std::move(label)) {
    // The value is a real text field, but this row already has its own
    // chrome: the field draws no well of its own and is right aligned.
    field_.setShowWell(false);
    field_.setAlignment(d2::TextAlign::Right);
    field_.setValue(std::move(value));
}

void CxArchiveNameRow::setValue(std::string value) {
    field_.setValue(std::move(value));
}

void CxArchiveNameRow::setEditing(bool editing) {
    editing_ = editing;
    field_.setEditing(editing);
}

void CxArchiveNameRow::setSelected(bool selected) {
    selected_ = selected;
}

CxMeasureResult CxArchiveNameRow::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {1.0f, 0.12f};
}

void CxArchiveNameRow::render(const RenderContext& ctx) const {
    renderCxMenuActionRow(ctx, bounds_, selected_, label_, std::string{});

    // The value and its caret are drawn by the text field, in the field's
    // own right-aligned slot. The colour is the row's business: an editing
    // value reads as active, a selected one as the current item.
    const Color valueColor = editing_
        ? ctx.theme.accent
        : (selected_ ? ctx.theme.textPrimary : ctx.theme.textInactive);
    const float rightInset = bounds_.centerX + bounds_.halfWidth - 0.045f;
    const float textWidth = bounds_.halfWidth * 0.62f;
    const LayoutRect valueRect{
        rightInset - textWidth,
        bounds_.centerY,
        textWidth * 0.5f,
        bounds_.halfHeight * 0.5f};
    field_.renderIn(ctx, valueRect, &valueColor);
}

CxUpdateResult CxArchiveNameRow::update(CxContext& ctx) {
    if (!editing_) {
        return CxUpdateResult::None;
    }

    // The field owns the typing. It consumes the keys and posts the submit
    // or cancel action; the row forwards that action to whoever owns it.
    const CxUpdateResult result = field_.update(ctx);
    const std::optional<CxAction> action = field_.consumeAction();
    if (action.has_value()) {
        editing_ = false;
        postAction(*action);
        return CxUpdateResult::Consumed;
    }
    return result;
}

CxUpdateResult CxArchiveNameRow::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    (void)ctx;
    (void)bounds;
    return CxUpdateResult::None;
}

} // namespace uniscope::complexui
