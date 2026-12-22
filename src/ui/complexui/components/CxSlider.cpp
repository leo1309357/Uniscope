/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxSlider.h"

#include "../draw/CxSurfaceDraw.h"
#include "../input/CxPointer.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>

namespace uniscope::complexui {

CxSlider::CxSlider(std::string label, float minValue, float maxValue, float value)
    : label_(std::move(label)),
      minValue_(minValue),
      maxValue_(maxValue),
      value_(std::clamp(value, minValue, maxValue)) {}

void CxSlider::setValue(float value) {
    value_ = std::clamp(value, minValue_, maxValue_);
}

void CxSlider::setOnChange(std::function<void(float)> onChange) {
    onChange_ = std::move(onChange);
}

CxMeasureResult CxSlider::measure(const MeasureContext& ctx) const {
    (void)ctx;
    return {0.9f, 0.06f};
}

void CxSlider::render(const RenderContext& ctx) const {
    const float t = (value_ - minValue_) / std::max(0.001f, maxValue_ - minValue_);
    const LayoutRect track{bounds().centerX, bounds().centerY, bounds().halfWidth, 0.007f};
    drawCxMeter(ctx.renderer, ctx.aspect, track, t, ctx.theme.well, ctx.theme.sliderFill);
    const float thumbX = bounds().centerX - bounds().halfWidth + bounds().halfWidth * 2.0f * t;
    ctx.renderer.drawRect(
        thumbX,
        bounds().centerY,
        0.0065f,
        0.017f,
        ctx.aspect,
        ctx.theme.accent.r,
        ctx.theme.accent.g,
        ctx.theme.accent.b);
    ctx.renderer.drawRectAlpha(
        thumbX,
        bounds().centerY + 0.010f,
        0.0048f,
        0.0009f,
        ctx.aspect,
        ctx.theme.textPrimary.r,
        ctx.theme.textPrimary.g,
        ctx.theme.textPrimary.b,
        0.40f);
}

CxUpdateResult CxSlider::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (!pointerOver(bounds, ctx.input->pointer) || !pointerClicked(ctx.input->pointer)) {
        return CxUpdateResult::None;
    }
    const float left = bounds.centerX - bounds.halfWidth;
    const float t = std::clamp((ctx.input->pointer.x - left) / std::max(0.001f, bounds.halfWidth * 2.0f), 0.0f, 1.0f);
    setValue(minValue_ + (maxValue_ - minValue_) * t);
    if (onChange_) {
        onChange_(value_);
    }
    return CxUpdateResult::Consumed;
}

} // namespace uniscope::complexui
