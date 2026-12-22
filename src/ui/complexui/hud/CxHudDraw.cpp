/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxHudDraw.h"

#include "CxHudFormat.h"
#include "CxHudLayout.h"
#include "CxHudStyle.h"

#include "../draw/CxPanelDraw.h"
#include "../draw/CxSurfaceDraw.h"
#include "../text/CxTextWrap.h"

#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <vector>

namespace uniscope::complexui {

namespace {

using namespace hudstyle;

float clamp01(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

Color lerpColor(Color from, Color to, float t) {
    return {
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t,
    };
}

Color brighten(Color color, float amount) {
    return lerpColor(color, {1.0f, 1.0f, 1.0f}, amount);
}

Color hudReadableTextColor(Color color) {
    const float luminance = color.r * 0.2126f + color.g * 0.7152f + color.b * 0.0722f;
    const float lift = std::clamp((0.84f - luminance) * 0.75f, 0.12f, 0.30f);
    return brighten(color, lift);
}

void drawHudRectAlpha(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color,
    float alpha) {
    if (alpha <= 0.0f || halfWidth <= 0.0f || halfHeight <= 0.0f) {
        return;
    }
    renderer.drawRectAlpha(
        centerX,
        centerY,
        halfWidth,
        halfHeight,
        framebufferAspect,
        color.r,
        color.g,
        color.b,
        alpha);
}

void drawHudHairlineH(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float centerX,
    float y,
    float halfWidth,
    const Color& color,
    float alpha = kHairlineAlpha) {
    drawHudRectAlpha(renderer, framebufferAspect, centerX, y, halfWidth, kHairline * 0.5f, color, alpha);
}

void drawFlatBar(
    d2::Renderer2D& renderer,
    float x,
    float y,
    float halfWidth,
    float barHalfHeight,
    float fraction,
    float framebufferAspect,
    const Theme& theme) {
    drawCxMeter(renderer, framebufferAspect, {x, y, halfWidth, barHalfHeight}, fraction,
        theme.hudWell, hudFractionColor(fraction, theme), kTrackAlpha);
}

float sectionRuleWidth(float width, d2::TextAlign align) {
    const float rule = std::min(width * 0.42f, 0.16f);
    if (align == d2::TextAlign::Right) {
        return rule;
    }
    if (align == d2::TextAlign::Center) {
        return std::min(width * 0.28f, 0.12f);
    }
    return rule;
}

float sectionRuleCenterX(float anchorX, float width, d2::TextAlign align, float ruleHalfWidth) {
    if (align == d2::TextAlign::Right) {
        return anchorX - ruleHalfWidth;
    }
    if (align == d2::TextAlign::Center) {
        return anchorX;
    }
    return anchorX + ruleHalfWidth;
}

// Comment translated to English.
// Comment translated to English.

} // namespace

Color hudFractionColor(float fraction, const Theme& theme) {
    const float clamped = clamp01(fraction);
    if (clamped <= 0.30f) {
        return theme.statusDanger;
    }
    if (clamped <= 0.60f) {
        return theme.statusWarning;
    }
    return theme.statusGood;
}

void drawHudPlate(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    float alpha) {
    CxSurfaceStyle style;
    style.alpha = alpha;
    style.emphasis = 0.62f;
    drawCxSurface(renderer, framebufferAspect, theme, bounds, CxSurfaceRole::HudPanel, style);
}

void drawHudWell(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    float alpha) {
    CxSurfaceStyle style;
    style.alpha = alpha;
    drawCxSurface(renderer, framebufferAspect, theme, bounds, CxSurfaceRole::HudInset, style);
}

void drawHudSlotCell(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    bool occupied,
    bool selected,
    bool hovered) {
    drawCxSlotCell(renderer, framebufferAspect, theme, bounds, occupied, selected, hovered, CxSlotLayer::Hud);
}

void drawHudSlotBorder(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const LayoutRect& bounds,
    const Color& color,
    float alpha) {
    const float thickness = std::min(0.0012f, std::min(bounds.halfWidth, bounds.halfHeight) * 0.12f);
    drawCxHairlineRing(renderer, framebufferAspect, bounds, color, alpha, thickness);
}

void drawHudTabCell(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    bool selected,
    bool hovered) {
    drawCxSlotCell(renderer, framebufferAspect, theme, bounds, false, selected, hovered, CxSlotLayer::Hud);
}

void drawHudRect(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color) {
    renderer.drawRect(
        centerX,
        centerY,
        std::max(0.0f, halfWidth),
        std::max(0.0f, halfHeight),
        framebufferAspect,
        color.r,
        color.g,
        color.b);
}

void drawHudTextInRect(
    d2::Renderer2D& renderer,
    const std::string& text,
    float anchorX,
    float y,
    float scale,
    float maxWidth,
    d2::TextAlign align,
    float framebufferAspect,
    const Color& color,
    std::optional<d2::FontRole> role) {
    const float shadowOffset = std::max(kTextShadowOffset, scale * 0.12f);
    constexpr Color shadow{0.008f, 0.010f, 0.016f};
    renderer.drawTextInWidth(
        text,
        anchorX + shadowOffset,
        y - shadowOffset,
        scale,
        maxWidth,
        align,
        framebufferAspect,
        shadow.r,
        shadow.g,
        shadow.b,
        role);

    const Color readable = hudReadableTextColor(color);
    renderer.drawTextInWidth(
        text,
        anchorX,
        y,
        scale,
        maxWidth,
        align,
        framebufferAspect,
        readable.r,
        readable.g,
        readable.b,
        role);
}

int hudWrappedLineCount(
    const d2::Renderer2D& renderer,
    const std::string& text,
    float scale,
    float maxWidth) {
    return std::max(1, static_cast<int>(cachedWrapTextLines(renderer, text, scale, maxWidth, 8).size()));
}

void drawHudWrappedTextInRect(
    d2::Renderer2D& renderer,
    const std::string& text,
    float anchorX,
    float y,
    float scale,
    float maxWidth,
    int maxLines,
    d2::TextAlign align,
    float framebufferAspect,
    const Color& color) {
    const std::vector<std::string>& lines = cachedWrapTextLines(renderer, text, scale, maxWidth, maxLines);
    if (lines.empty()) {
        return;
    }

    const float lineStep = hudTextHeight(scale) + 0.004f;
    for (std::size_t index = 0; index < lines.size(); ++index) {
        drawHudTextInRect(
            renderer,
            lines[index],
            anchorX,
            y - lineStep * static_cast<float>(index),
            scale,
            maxWidth,
            align,
            framebufferAspect,
            color);
    }
}

void drawHudSectionHeaderRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float anchorX,
    float topY,
    float width,
    float scale,
    d2::TextAlign align,
    const Theme& theme) {
    const float textH = hudTextHeight(scale);
    const float ruleHalf = sectionRuleWidth(width, align) * 0.5f;
    const float ruleY = topY - textH - kSectionGap;
    drawHudRectAlpha(
        renderer,
        framebufferAspect,
        sectionRuleCenterX(anchorX, width, align, ruleHalf),
        ruleY,
        ruleHalf,
        kAccentRule * 0.5f,
        theme.accent,
        kAccentRuleAlpha);
}

void drawHudSectionHeaderTexts(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float anchorX,
    float topY,
    float width,
    const std::string& label,
    float scale,
    d2::TextAlign align,
    const Theme& theme) {
    drawHudTextInRect(renderer, label, anchorX, topY, scale, width, align, framebufferAspect, theme.accent);
}

void drawHudSectionHeader(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float anchorX,
    float topY,
    float width,
    const std::string& label,
    float scale,
    d2::TextAlign align,
    const Theme& theme) {
    drawHudSectionHeaderRects(renderer, framebufferAspect, anchorX, topY, width, scale, align, theme);
    drawHudSectionHeaderTexts(renderer, framebufferAspect, anchorX, topY, width, label, scale, align, theme);
}

void drawHudHeroMeter(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float valueX,
    float topY,
    float rowWidth,
    const std::string& label,
    float fraction,
    float scale,
    const Theme& theme) {
    // Legacy single-pass entry: same pixels as Rects+Texts (rule sits below
    // the label, bar below the value - no overlaps either way).
    drawHudHeroMeterRects(renderer, framebufferAspect, labelX, topY, rowWidth, fraction, scale, theme);
    drawHudHeroMeterTexts(
        renderer, framebufferAspect, labelX, valueX, topY, rowWidth, label, fraction, scale, theme);
}

void drawHudHeroMeterRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float topY,
    float rowWidth,
    float fraction,
    float scale,
    const Theme& theme) {
    drawHudSectionHeaderRects(
        renderer, framebufferAspect, labelX, topY, rowWidth, scale, d2::TextAlign::Left, theme);

    const float headerH = hudTextHeight(scale);
    const float valueY = topY - headerH - kSectionGap - 0.006f;
    const float barY = valueY - hudTextHeight(scale) - 0.016f;
    drawFlatBar(
        renderer,
        labelX + rowWidth * 0.5f,
        barY,
        rowWidth * 0.5f,
        kHeroBarHeight * 0.5f,
        fraction,
        framebufferAspect,
        theme);
}

void drawHudHeroMeterTexts(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float valueX,
    float topY,
    float rowWidth,
    const std::string& label,
    float fraction,
    float scale,
    const Theme& theme) {
    drawHudSectionHeaderTexts(
        renderer, framebufferAspect, labelX, topY, rowWidth, label, scale, d2::TextAlign::Left, theme);

    const float headerH = hudTextHeight(scale);
    const float valueY = topY - headerH - kSectionGap - 0.006f;
    drawHudTextInRect(
        renderer,
        hudCompactPercent(fraction),
        valueX,
        valueY,
        scale * 1.04f,
        rowWidth,
        d2::TextAlign::Right,
        framebufferAspect,
        hudFractionColor(fraction, theme));
}

float hudHeroMeterHeight(const d2::Renderer2D& renderer, float scale) {
    return hudTextHeight(scale) * 2.0f + kHeroBarHeight + 0.038f;
}

void drawHudHorizontalBar(
    d2::Renderer2D& renderer,
    float x,
    float y,
    float halfWidth,
    float halfHeight,
    float fraction,
    float framebufferAspect,
    const Theme& theme) {
    const float barHalf = halfHeight > 0.0f ? halfHeight : kBarHeight * 0.5f;
    drawFlatBar(renderer, x, y, halfWidth, barHalf, fraction, framebufferAspect, theme);
}

void drawHudMetricRowRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float topY,
    float rowWidth,
    float fraction,
    float scale,
    const Theme& theme) {
    const float valueY = topY - hudTextHeight(scale) - 0.008f;
    const float barY = valueY - hudTextHeight(scale * 0.92f) - 0.012f;
    drawFlatBar(
        renderer,
        labelX + rowWidth * 0.5f,
        barY,
        rowWidth * 0.5f,
        kBarHeight * 0.5f,
        fraction,
        framebufferAspect,
        theme);
}

void drawHudMetricRowTexts(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float valueX,
    float topY,
    float rowWidth,
    const std::string& label,
    float fraction,
    float scale,
    const Theme& theme) {
    const float labelY = topY;
    const float valueY = topY - hudTextHeight(scale) - 0.008f;
    drawHudTextInRect(renderer, label, labelX, labelY, scale, rowWidth, d2::TextAlign::Left, framebufferAspect, theme.textDim);
    drawHudTextInRect(
        renderer,
        hudCompactPercent(fraction),
        valueX,
        valueY,
        scale * 0.92f,
        rowWidth,
        d2::TextAlign::Right,
        framebufferAspect,
        hudFractionColor(fraction, theme));
}

void drawHudMetricRow(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float valueX,
    float topY,
    float rowWidth,
    const std::string& label,
    float fraction,
    float scale,
    const Theme& theme) {
    // Same pixels as Rects+Texts: bar sits below both labels, no overlaps.
    drawHudMetricRowRects(renderer, framebufferAspect, labelX, topY, rowWidth, fraction, scale, theme);
    drawHudMetricRowTexts(
        renderer, framebufferAspect, labelX, valueX, topY, rowWidth, label, fraction, scale, theme);
}

float hudMetricRowHeight(const d2::Renderer2D& renderer, float scale) {
    return hudTextHeight(scale) * 1.92f + kBarHeight + 0.034f;
}

void drawHudStatusBlock(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float rightX,
    float topY,
    float width,
    const std::string& label,
    const std::string& value,
    float scale,
    const Color& valueColor,
    const Theme& theme) {
    const float labelScale = scale * 0.78f;
    const float valueScale = scale * 0.94f;
    const float labelH = hudTextHeight(labelScale);
    const float valueY = topY - labelH - 0.014f;

    drawHudTextInRect(renderer, label, rightX, topY, labelScale, width, d2::TextAlign::Right, framebufferAspect, theme.textDim);
    drawHudWrappedTextInRect(
        renderer,
        value,
        rightX,
        valueY,
        valueScale,
        width,
        2,
        d2::TextAlign::Right,
        framebufferAspect,
        valueColor);
}

float hudStatusBlockHeight(const d2::Renderer2D& renderer, float scale) {
    return hudTextHeight(scale * 0.78f) + 0.014f + hudTextHeight(scale * 0.94f) + 0.010f;
}

float hudStatusBlockHeight(
    const d2::Renderer2D& renderer,
    float scale,
    const std::string& value,
    float width) {
    const float valueScale = scale * 0.94f;
    // Draw caps at 2 lines, so wrap with the same cap: min(2, n) is identical
    // either way, and sizing + drawing then share one cache entry.
    const int valueLines = std::min(
        2, static_cast<int>(cachedWrapTextLines(renderer, value, valueScale, width, 2).size()));
    const int lines = std::max(1, valueLines);
    return hudTextHeight(scale * 0.78f)
        + 0.014f
        + hudTextHeight(valueScale) * static_cast<float>(lines)
        + 0.004f * static_cast<float>(std::max(0, lines - 1))
        + 0.010f;
}

void drawHudBannerRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const d2::Rect& viewport,
    float centerY,
    const Theme& theme) {
    const float halfW = viewport.halfExtents().x * 0.62f;
    const float halfH = 0.048f;
    const Color alertFill = lerpColor(theme.panelInner, theme.statusDanger, 0.38f);

    drawHudRectAlpha(renderer, framebufferAspect, 0.0f, centerY, halfW, halfH, alertFill, 0.88f);
    drawHudRectAlpha(
        renderer,
        framebufferAspect,
        -halfW + kCornerThick,
        centerY,
        kCornerThick,
        halfH,
        theme.statusDanger,
        0.96f);
    drawHudHairlineH(renderer, framebufferAspect, 0.0f, centerY + halfH - 0.003f, halfW * 0.86f, theme.statusDanger, 0.55f);
}

void drawHudBannerTexts(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const d2::Rect& viewport,
    float centerY,
    float scale,
    const std::string& title,
    const Theme& theme) {
    drawHudTextInRect(
        renderer,
        title,
        0.0f,
        centerY + scale * 2.5f,
        scale,
        viewport.halfExtents().x * 1.10f,
        d2::TextAlign::Center,
        framebufferAspect,
        theme.textPrimary);
}

void drawHudBanner(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const d2::Rect& viewport,
    float centerY,
    float scale,
    const std::string& title,
    const Theme& theme) {
    // Same pixels as Rects+Texts: the title sits on the fill.
    drawHudBannerRects(renderer, framebufferAspect, viewport, centerY, theme);
    drawHudBannerTexts(renderer, framebufferAspect, viewport, centerY, scale, title, theme);
}

void drawHudCaption(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float centerX,
    float y,
    float scale,
    float maxWidth,
    const std::string& text,
    const Color& color) {
    drawHudTextInRect(
        renderer,
        text,
        centerX,
        y,
        scale,
        maxWidth,
        d2::TextAlign::Center,
        framebufferAspect,
        color);
}

} // namespace uniscope::complexui
