/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxCheckbox.h"

#include "../CxSound.h"
#include "../input/CxPointer.h"
#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

Color lerpColor(Color from, Color to, float t) {
    return {
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t,
    };
}

} // namespace

void drawCxCheckboxBox(
    const RenderContext& ctx,
    float centerX,
    float centerY,
    bool checked,
    float boxSize) {
    // Comment translated to English.
    const Color boxFill = checked
        ? lerpColor(ctx.theme.accentDim, ctx.theme.accent, 0.34f)
        : lerpColor(ctx.theme.sliderTrack, ctx.theme.well.edgeDark, 0.42f);
    const Color boxLight = checked
        ? lerpColor(ctx.theme.accent, ctx.theme.textPrimary, 0.18f)
        : ctx.theme.well.edgeLight;
    const Color boxShade = checked
        ? lerpColor(ctx.theme.panelOuter, ctx.theme.background, 0.42f)
        : ctx.theme.well.edgeDark;

    ctx.renderer.drawRectAlpha(
        centerX + 0.002f,
        centerY - 0.002f,
        boxSize * 1.08f,
        boxSize * 1.08f,
        ctx.aspect,
        ctx.theme.background.r,
        ctx.theme.background.g,
        ctx.theme.background.b,
        0.34f);
    ctx.renderer.drawRect(
        centerX,
        centerY,
        boxSize * 0.94f,
        boxSize * 0.94f,
        ctx.aspect,
        boxFill.r,
        boxFill.g,
        boxFill.b);
    ctx.renderer.drawRectAlpha(
        centerX,
        centerY + boxSize * 0.54f,
        boxSize * 0.74f,
        0.0008f,
        ctx.aspect,
        boxLight.r,
        boxLight.g,
        boxLight.b,
        0.36f);
    ctx.renderer.drawRectAlpha(
        centerX,
        centerY - boxSize * 0.54f,
        boxSize * 0.74f,
        0.0008f,
        ctx.aspect,
        boxShade.r,
        boxShade.g,
        boxShade.b,
        0.40f);
    if (checked) {
        ctx.renderer.drawRect(
            centerX,
            centerY,
            boxSize * 0.46f,
            boxSize * 0.46f,
            ctx.aspect,
            ctx.theme.textOnAccent.r,
            ctx.theme.textOnAccent.g,
            ctx.theme.textOnAccent.b);
        ctx.renderer.drawRectAlpha(
            centerX,
            centerY,
            boxSize * 0.68f,
            boxSize * 0.68f,
            ctx.aspect,
            ctx.theme.accent.r,
            ctx.theme.accent.g,
            ctx.theme.accent.b,
            0.18f);
    }
}

CxCheckbox::CxCheckbox(std::string label, bool checked)
    : label_(std::move(label)),
      checked_(checked) {}

void CxCheckbox::setChecked(bool checked) { checked_ = checked; }

void CxCheckbox::setOnChange(std::function<void(bool)> onChange) {
    onChange_ = std::move(onChange);
}

CxMeasureResult CxCheckbox::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {0.7f, 0.04f};
}

void CxCheckbox::render(const RenderContext& ctx) const {
    const float box = 0.018f;
    const float boxCenterX = bounds().centerX - bounds().halfWidth + box;
    drawCxCheckboxBox(ctx, boxCenterX, bounds().centerY, checked_, box);

    drawCxTextInWidth(
        ctx,
        label_,
        bounds().centerX - bounds().halfWidth + box * 3.0f,
        bounds().centerY,
        cxMenuRowLabelScale(ctx.layout.metrics()),
        std::max(0.0f, bounds().halfWidth * 2.0f - box * 3.4f),
        d2::TextAlign::Left,
        ctx.theme.textPrimary);
}

CxUpdateResult CxCheckbox::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (!pointerOver(bounds, ctx.input->pointer) || !pointerClicked(ctx.input->pointer)) {
        return CxUpdateResult::None;
    }
    checked_ = !checked_;
    if (onChange_) {
        onChange_(checked_);
    }
    playCxUi(ctx, CxFeedback::Confirm);
    return CxUpdateResult::Consumed;
}

} // namespace uniscope::complexui
