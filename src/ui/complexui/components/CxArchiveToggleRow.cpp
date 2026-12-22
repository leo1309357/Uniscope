/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxArchiveToggleRow.h"

#include "../CxLocalization.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"
#include "../text/CxText.h"
#include "CxCheckbox.h"
#include "CxMenuRow.h"

namespace uniscope::complexui {

namespace {

// The box is a touch smaller than the settings field's, because here it sits
// at the far end of a row rather than owning the row's left edge.
constexpr float kToggleBoxSize = 0.016f;

} // namespace

CxArchiveToggleRow::CxArchiveToggleRow(std::string label, bool checked)
    : label_(std::move(label)),
      checked_(checked) {}

void CxArchiveToggleRow::setChecked(bool checked) {
    checked_ = checked;
}

void CxArchiveToggleRow::setOnChange(std::function<void(bool)> onChange) {
    onChange_ = std::move(onChange);
}

void CxArchiveToggleRow::setSelected(bool selected) {
    selected_ = selected;
}

CxMeasureResult CxArchiveToggleRow::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {1.0f, 0.12f};
}

void CxArchiveToggleRow::render(const RenderContext& ctx) const {
    renderCxMenuActionRow(ctx, bounds_, selected_, label_, std::string{});

    const float boxCenterX = bounds_.centerX + bounds_.halfWidth - 0.045f;
    drawCxCheckboxBox(ctx, boxCenterX, bounds_.centerY, checked_, kToggleBoxSize);

    // The state is also spelled out, because a box alone is a small thing to
    // read at a glance and the row is about a decision, not a decoration.
    const Color& hintColor = selected_ ? ctx.theme.accentDim : ctx.theme.textDim;
    drawCxTextInWidth(
        ctx,
        checked_ ? tr("settings.value.on").c_str() : tr("settings.value.off").c_str(),
        boxCenterX - kToggleBoxSize * 2.6f,
        bounds_.centerY,
        cxMenuRowHintScale(ctx.layout.metrics()),
        bounds_.halfWidth * 0.40f,
        d2::TextAlign::Right,
        hintColor);
}

void CxArchiveToggleRow::flip(CxContext& ctx) {
    checked_ = !checked_;
    if (onChange_) {
        onChange_(checked_);
    }
    playCxUi(ctx, CxFeedback::Confirm);
}

CxUpdateResult CxArchiveToggleRow::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (!pointerOver(bounds, ctx.input->pointer)) {
        return CxUpdateResult::None;
    }
    if (!ctx.input->pointer.leftPressed) {
        return CxUpdateResult::None;
    }
    flip(ctx);
    return CxUpdateResult::Consumed;
}

CxUpdateResult CxArchiveToggleRow::update(CxContext& ctx) {
    if (!selected_) {
        return CxUpdateResult::None;
    }
    if (!ctx.input->confirm) {
        return CxUpdateResult::None;
    }
    flip(ctx);
    return CxUpdateResult::Consumed;
}

} // namespace uniscope::complexui
