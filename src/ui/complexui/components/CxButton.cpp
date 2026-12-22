/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxButton.h"

#include "../CxSound.h"
#include "../draw/CxHighlightDraw.h"
#include "../draw/CxPanelDraw.h"
#include "../input/CxPointer.h"
#include "../text/CxRichText.h"
#include "../text/CxText.h"
#include "../input/CxTooltip.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

// Comment translated to English.
constexpr float kPressFlashSeconds = 0.34f;

Color lerpColor(Color from, Color to, float t) {
    return {
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t,
    };
}

void drawAlphaBar(
    d2::Renderer2D& renderer,
    float aspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color,
    float alpha) {
    if (halfWidth <= 0.0f || halfHeight <= 0.0f || alpha <= 0.0f) {
        return;
    }
    renderer.drawRectAlpha(centerX, centerY, halfWidth, halfHeight, aspect, color.r, color.g, color.b, alpha);
}

} // namespace

CxButton::CxButton(std::string label, CxAction action)
    : label_(std::move(label)),
      action_(action) {}

void CxButton::setLabel(std::string label) {
    label_ = std::move(label);
}

void CxButton::setSelected(bool selected) {
    selected_ = selected;
}

void CxButton::setHovered(bool hovered) {
    hovered_ = hovered;
}

void CxButton::setPressed(bool pressed) {
    if (pressed == pressed_) {
        return;
    }
    pressed_ = pressed;
    if (pressed) {
        // Comment translated to English.
        pressTimer_ = 0.0f;
        pressProgress_ = 0.0f;
    }
}

void CxButton::advancePressAnimation(float deltaSeconds) {
    if (pressProgress_ >= 1.0f) {
        return;
    }
    pressTimer_ += deltaSeconds;
    pressProgress_ = std::min(1.0f, pressTimer_ / kPressFlashSeconds);
}

CxMeasureResult CxButton::measure(const MeasureContext& ctx) const {
    const float scale = cxButtonPreferredScale(CxResponsiveLayout::fromAspect(ctx.aspect).metrics());
    const float maxWidth = ctx.maxWidth > 0.0f ? ctx.maxWidth : cxCenteredTextMaxWidth(CxResponsiveLayout::fromAspect(ctx.aspect).metrics());
    const RichTextLayout& layout = cachedEstimateLayout(
        RichTextDocument::plain(label_, {}),
        scale,
        maxWidth,
        1);
    const float paddedWidth = layout.width + std::max(0.08f, scale * 5.2f);
    const float comfortableMinWidth = scale * 9.5f;
    return {std::min(std::max(paddedWidth, comfortableMinWidth), maxWidth), layout.height + 0.03f};
}

void CxButton::render(const RenderContext& ctx) const {
    const float scale = cxButtonPreferredScale(ctx.layout.metrics());
    const float maxWidth = bounds().halfWidth > 0.0f ? bounds().halfWidth * 2.0f : cxCenteredTextMaxWidth(ctx.layout.metrics());
    const FittedText fitted = fitCxCenteredText(ctx.renderer, label_, bounds().centerY, scale, maxWidth);

    CxButtonState state = CxButtonState::Rest;
    if (pressed_) {
        state = CxButtonState::Pressed;
    } else if (hovered_ || selected_) {
        state = CxButtonState::Hover;
    }
    drawCxButtonPlate(
        ctx.renderer,
        ctx.aspect,
        ctx.theme,
        bounds(),
        state,
        pressProgress_,
        selected_);

    Color textColor = ctx.theme.textInactive;
    if (state == CxButtonState::Hover) {
        textColor = ctx.theme.textPrimary;
    } else if (state == CxButtonState::Pressed) {
        textColor = lerpColor(ctx.theme.textPrimary, ctx.theme.textDim, 0.22f);
    }
    ctx.renderer.drawText(
        label_.c_str(),
        bounds().centerX - fitted.width * 0.5f,
        fitted.lineTopY,
        fitted.scale,
        ctx.aspect,
        textColor.r,
        textColor.g,
        textColor.b);
}

CxUpdateResult CxButton::updatePointer(CxContext& ctx, const LayoutRect& bounds) {
    if (!pointerOver(bounds, ctx.input->pointer)) {
        hovered_ = false;
        return CxUpdateResult::None;
    }

    hovered_ = true;
    // The pointer is on this button: it is the hover tip target.
    reportTip(ctx, false);

    if (!ctx.input->pointer.leftPressed) {
        return CxUpdateResult::None;
    }

    postAction(action_);
    playCxUi(ctx, CxFeedback::Confirm);
    return CxUpdateResult::Consumed;
}

} // namespace uniscope::complexui
