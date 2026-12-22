/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxText.h"

#include "../draw/CxHighlightDraw.h"
#include "../draw/CxPanelDraw.h"
#include "CxRichText.h"
#include "../../../gfx/Renderer2D.h"
#include "../../../gfx/SdfFont.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

float aspectTextFactor(float aspect) {
    return std::clamp(aspect / 1.78f, 0.85f, 1.08f);
}

} // namespace

float cxCenteredTextMaxWidth(const CxResponsiveMetrics& metrics) {
    return metrics.safeHalfWidth * 2.0f - metrics.sideInset * 2.0f;
}

// 字号 = 基准字号 × 宽高比修正 × 用户档位。档位在这里统一乘一次，其它地方
// 不再各自乘：一个文字元素只会经过这几个函数之一，重复乘会让两处不同步。
float cxHintPreferredScale(const CxResponsiveMetrics& metrics) {
    return 0.010f * aspectTextFactor(metrics.aspect) * metrics.uiScale;
}

float cxButtonPreferredScale(const CxResponsiveMetrics& metrics) {
    return 0.014f * aspectTextFactor(metrics.aspect) * metrics.uiScale;
}

float cxSubtitlePreferredScale(const CxResponsiveMetrics& metrics) {
    return 0.0115f * aspectTextFactor(metrics.aspect) * metrics.uiScale;
}

float cxMenuRowLabelScale(const CxResponsiveMetrics& metrics) {
    return 0.012f * aspectTextFactor(metrics.aspect) * metrics.densityScale * metrics.uiScale;
}

float cxMenuRowHintScale(const CxResponsiveMetrics& metrics) {
    return 0.010f * aspectTextFactor(metrics.aspect) * metrics.densityScale * metrics.uiScale;
}

float cxLegacyLineHeight(float scale) {
    return d2::SdfFont::kLegacyLineHeight * scale;
}

float cxFitSingleLineScale(const RichTextDocument& document, float preferredScale, float maxWidth) {
    // Single-line display text (main title, headings, hyperlinks) caps its
    // preferred scale at what the available width can actually hold.
    //
    // The rich-text single-line layout wraps what does not fit and the caller
    // keeps only the first line, so "the gear made the label too big" would
    // show up as a truncated word - "ERAPH" instead of "ERAPHANIS". Capping
    // here means a bigger UI gear stops at the largest size that still fits,
    // and never loses a character.
    if (preferredScale <= 0.0f || maxWidth <= 0.0f) {
        return preferredScale;
    }
    float unitWidth = 0.0f;
    for (const TextSpan& span : document.spans) {
        unitWidth += d2::SdfFont::estimatedUiTextWidth(span.text, 1.0f);
    }
    if (unitWidth <= 0.0f) {
        return preferredScale;
    }
    return std::min(preferredScale, maxWidth / unitWidth);
}

float cxCenteredLineTopY(float centerY, float textHeight, float textScale) {
    return centerY + (textHeight - textScale) * 0.5f;
}

CachedFit cachedFitText(
    d2::Renderer2D& renderer,
    const std::string& text,
    float preferredScale,
    float maxWidth) {
    struct Entry {
        std::string text;
        float preferredScale = 0.0f;
        float maxWidth = 0.0f;
        std::uint64_t epoch = 0;
        float scale = 0.0f;
        float width = 0.0f;
        float height = 0.0f;
        bool occupied = false;
    };
    thread_local Entry entries[16];
    thread_local std::size_t nextSlot = 0;
    const std::uint64_t epoch = renderer.fontEpoch();
    for (const Entry& entry : entries) {
        if (entry.occupied && entry.epoch == epoch && entry.preferredScale == preferredScale
            && entry.maxWidth == maxWidth && entry.text == text) {
            return {entry.scale, entry.width, entry.height};
        }
    }
    const float scale = renderer.fitTextScale(text, preferredScale, maxWidth);
    const d2::TextMetrics metrics = renderer.measureText(text, scale);
    Entry& slot = entries[nextSlot];
    nextSlot = (nextSlot + 1) % (sizeof(entries) / sizeof(entries[0]));
    slot.text = text;
    slot.preferredScale = preferredScale;
    slot.maxWidth = maxWidth;
    slot.epoch = epoch;
    slot.scale = scale;
    slot.width = metrics.width;
    slot.height = metrics.height;
    slot.occupied = true;
    return {scale, metrics.width, metrics.height};
}

FittedText fitCxCenteredText(
    d2::Renderer2D& renderer,
    const std::string& text,
    float centerY,
    float preferredScale,
    float maxWidth) {
    const CachedFit fit = cachedFitText(renderer, text, preferredScale, maxWidth);
    const float lineTopY = cxCenteredLineTopY(centerY, fit.height, fit.scale);
    return {fit.scale, fit.width, fit.height, lineTopY};
}

void drawCxTextInWidth(
    const RenderContext& ctx,
    const std::string& text,
    float anchorX,
    float centerY,
    float preferredScale,
    float maxWidth,
    d2::TextAlign align,
    const Color& color) {
    const CachedFit fit = cachedFitText(ctx.renderer, text, preferredScale, maxWidth);
    const float lineTopY = cxCenteredLineTopY(centerY, fit.height, fit.scale);
    float x = anchorX;
    if (align == d2::TextAlign::Center) {
        x -= fit.width * 0.5f;
    } else if (align == d2::TextAlign::Right) {
        x -= fit.width;
    }
    ctx.renderer.drawText(text.c_str(), x, lineTopY, fit.scale, ctx.aspect, color.r, color.g, color.b);
}

void drawCxCenteredText(
    const RenderContext& ctx,
    const std::string& text,
    float centerY,
    float preferredScale,
    const Color& color) {
    drawCxTextInWidth(
        ctx,
        text,
        0.0f,
        centerY,
        preferredScale,
        cxCenteredTextMaxWidth(ctx.layout.metrics()),
        d2::TextAlign::Center,
        color);
}

void drawCxTextHighlight(
    d2::Renderer2D& renderer,
    float aspect,
    const Theme& theme,
    float centerX,
    float centerY,
    float textWidth,
    float textHeight,
    float textScale) {
    constexpr float kPadX = 0.028f;
    constexpr float kPadY = 0.014f;
    const float halfWidth = textWidth * 0.5f + kPadX;
    const float halfHeight = std::max(textHeight * 0.5f, textScale * 0.5f) + kPadY;
    // Comment translated to English.
    drawCxButtonPlate(
        renderer,
        aspect,
        theme,
        LayoutRect{centerX, centerY, halfWidth, halfHeight},
        CxButtonState::Hover,
        0.0f,
        false,
        0.85f);
}

} // namespace uniscope::complexui
