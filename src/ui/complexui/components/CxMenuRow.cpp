/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxMenuRow.h"

#include "../draw/CxHighlightDraw.h"
#include "../draw/CxPanelDraw.h"
#include "../text/CxText.h"
#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <vector>

namespace uniscope::complexui {

namespace {

constexpr float kDualLineMinGap = 0.006f;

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

float dualPrimaryScale(const CxResponsiveMetrics& metrics) {
    return cxMenuRowLabelScale(metrics);
}

float dualSecondaryScale(const CxResponsiveMetrics& metrics) {
    return cxMenuRowHintScale(metrics) * 0.95f;
}

float rowTextInset(const LayoutRect& bounds) {
    return bounds.centerX - bounds.halfWidth + 0.045f;
}

float rowHintAnchor(const LayoutRect& bounds) {
    return bounds.centerX + bounds.halfWidth - 0.045f;
}

FittedText fitRowText(
    const RenderContext& ctx,
    const std::string& text,
    float preferredScale,
    float maxWidth) {
    return fitCxCenteredText(ctx.renderer, text, 0.0f, preferredScale, maxWidth);
}

void drawFittedRowText(
    const RenderContext& ctx,
    const std::string& text,
    const FittedText& fitted,
    float anchorX,
    float centerY,
    d2::TextAlign align,
    const Color& color) {
    ctx.renderer.drawTextAligned(
        text,
        anchorX,
        cxCenteredLineTopY(centerY, fitted.height, fitted.scale),
        fitted.scale,
        align,
        ctx.aspect,
        color.r,
        color.g,
        color.b);
}

struct DualRowLayout {
    FittedText primary;
    FittedText secondary;
    float gap = 0.0f;
    float primaryCenterY = 0.0f;
    float secondaryCenterY = 0.0f;
};

DualRowLayout layoutDualRowText(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    const std::string& primary,
    const std::string& secondary,
    float primaryPreferredScale,
    float secondaryPreferredScale) {
    const float textMaxWidth = bounds.halfWidth * 1.55f;
    const float availableHeight = bounds.halfHeight * 2.0f * 0.90f;

    float primaryScale = primaryPreferredScale;
    float secondaryScale = secondaryPreferredScale;
    DualRowLayout layout;

    for (int attempt = 0; attempt < 5; ++attempt) {
        layout.primary = fitRowText(ctx, primary, primaryScale, textMaxWidth);
        layout.secondary = fitRowText(ctx, secondary, secondaryScale, textMaxWidth);
        layout.gap = std::max(
            kDualLineMinGap,
            (layout.primary.scale + layout.secondary.scale) * 0.30f);

        const float stackHeight = layout.primary.height + layout.gap + layout.secondary.height;
        if (stackHeight <= availableHeight || attempt == 4) {
            break;
        }

        const float shrink = std::clamp(availableHeight / stackHeight, 0.72f, 1.0f);
        primaryScale *= shrink;
        secondaryScale *= shrink;
    }

    layout.primaryCenterY = bounds.centerY + (layout.secondary.height + layout.gap) * 0.5f;
    layout.secondaryCenterY = bounds.centerY - (layout.primary.height + layout.gap) * 0.5f;
    return layout;
}

void drawDualRowLeft(
    const RenderContext& ctx,
    const std::string& primary,
    const std::string& secondary,
    const DualRowLayout& layout,
    float anchorX,
    const Color& primaryColor,
    const Color& secondaryColor) {
    drawFittedRowText(
        ctx,
        primary,
        layout.primary,
        anchorX,
        layout.primaryCenterY,
        d2::TextAlign::Left,
        primaryColor);
    drawFittedRowText(
        ctx,
        secondary,
        layout.secondary,
        anchorX,
        layout.secondaryCenterY,
        d2::TextAlign::Left,
        secondaryColor);
}

void drawDualRowCentered(
    const RenderContext& ctx,
    const std::string& primary,
    const std::string& secondary,
    const DualRowLayout& layout,
    const Color& primaryColor,
    const Color& secondaryColor) {
    drawFittedRowText(
        ctx,
        primary,
        layout.primary,
        -layout.primary.width * 0.5f,
        layout.primaryCenterY,
        d2::TextAlign::Left,
        primaryColor);
    drawFittedRowText(
        ctx,
        secondary,
        layout.secondary,
        -layout.secondary.width * 0.5f,
        layout.secondaryCenterY,
        d2::TextAlign::Left,
        secondaryColor);
}

} // namespace

void renderCxMenuRowChrome(
    const RenderContext& ctx, const LayoutRect& bounds, bool selected, bool hovered) {
    if (!selected && !hovered) {
        return;
    }

    drawCxButtonPlate(
        ctx.renderer,
        ctx.aspect,
        ctx.theme,
        bounds,
        CxButtonState::Hover,
        0.0f,
        selected,
        0.92f);
}

void renderCxMenuActionRow(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    bool selected,
    const std::string& label,
    const std::string& hintRight) {
    renderCxMenuRowChrome(ctx, bounds, selected);

    const Color& primaryColor = selected ? ctx.theme.textPrimary : ctx.theme.textInactive;
    const float labelScale = cxMenuRowLabelScale(ctx.layout.metrics());
    const float labelMaxWidth = hintRight.empty() ? bounds.halfWidth * 1.55f : bounds.halfWidth * 0.92f;
    drawCxTextInWidth(
        ctx,
        label,
        rowTextInset(bounds),
        bounds.centerY,
        labelScale,
        labelMaxWidth,
        d2::TextAlign::Left,
        primaryColor);

    if (!hintRight.empty()) {
        const Color& hintColor = selected ? ctx.theme.accentDim : ctx.theme.textDim;
        drawCxTextInWidth(
            ctx,
            hintRight,
            rowHintAnchor(bounds),
            bounds.centerY,
            cxMenuRowHintScale(ctx.layout.metrics()),
            bounds.halfWidth * 0.50f,
            d2::TextAlign::Right,
            hintColor);
    }
}

void renderCxMenuDualRow(
    const RenderContext& ctx,
    const LayoutRect& bounds,
    bool selected,
    const std::string& primary,
    const std::string& secondary) {
    renderCxMenuRowChrome(ctx, bounds, selected);

    const Color& primaryColor = selected ? ctx.theme.textPrimary : ctx.theme.textInactive;
    const DualRowLayout layout = layoutDualRowText(
        ctx,
        bounds,
        primary,
        secondary,
        dualPrimaryScale(ctx.layout.metrics()),
        dualSecondaryScale(ctx.layout.metrics()));
    drawDualRowLeft(
        ctx,
        primary,
        secondary,
        layout,
        rowTextInset(bounds),
        primaryColor,
        ctx.theme.textDim);
}

void renderCxMenuScreenEchoStatus(
    const RenderContext& ctx,
    float centerY,
    const std::string& displayName,
    const std::string& detailLine) {
    const float textMaxWidth = cxCenteredTextMaxWidth(ctx.layout.metrics());
    const float primaryScale = cxSubtitlePreferredScale(ctx.layout.metrics());
    const float secondaryScale = dualSecondaryScale(ctx.layout.metrics());
    const LayoutRect bounds{
        0.0f,
        centerY,
        textMaxWidth * 0.5f,
        primaryScale * 2.4f};
    const DualRowLayout layout = layoutDualRowText(
        ctx,
        bounds,
        displayName,
        detailLine,
        primaryScale,
        secondaryScale);
    drawDualRowCentered(
        ctx,
        displayName,
        detailLine,
        layout,
        ctx.theme.textDim,
        ctx.theme.textDim);
}

} // namespace uniscope::complexui
