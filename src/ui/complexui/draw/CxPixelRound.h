/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_PIXEL_ROUND_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_PIXEL_ROUND_H

// 像素级圆角矩形基元。
//
// 渲染器只有实心矩形，所以"圆角"是用一组小方块在四角堆出来的。
// 关键在于圆角半径必须落在像素网格上：这里的 radius 是 steps 个像素
// 单元的整数倍，所以放大或缩放分辨率时圆角不会抖成锯齿。
//
// 这些函数是 header-only 的内联实现：GUI 面板、PUI 面板、按钮、槽位
// 都用同一套基元，所以它们必须是同一份代码而不是各自的复制。

#include "../theme/CxTheme.h"

#include "../../../gfx/Renderer2D.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

inline Color cxLerpColor(Color from, Color to, float t) {
    return {
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t,
    };
}

struct CxPixelRoundMetrics {
    float cornerRadius = 0.0f;
    float pixelUnit = 0.0f;
    int steps = 3;
};

inline constexpr float kCxSeamOverlap = 0.0024f;
inline constexpr float kCxInnerEdgeBleed = 0.0008f;

inline CxPixelRoundMetrics cxPixelRoundMetrics(
    float halfWidth,
    float halfHeight,
    float cornerRadiusOverride = -1.0f) {
    CxPixelRoundMetrics metrics;
    if (halfWidth <= 0.0f || halfHeight <= 0.0f) {
        return metrics;
    }
    metrics.steps = std::min(halfWidth, halfHeight) < 0.08f ? 4 : 6;
    if (cornerRadiusOverride >= 0.0f) {
        metrics.cornerRadius = cornerRadiusOverride;
    } else {
        // 圆角要克制：板子读成"一块有厚度的漆板"，不是"一根管子"。
        metrics.cornerRadius =
            std::clamp(std::min(halfWidth, halfHeight) * 0.060f, 0.0035f, 0.018f);
    }
    metrics.cornerRadius = std::min(metrics.cornerRadius, halfWidth);
    metrics.cornerRadius = std::min(metrics.cornerRadius, halfHeight);
    metrics.pixelUnit = metrics.cornerRadius / static_cast<float>(metrics.steps);
    return metrics;
}

// 内缩一圈的同心圆角：内层面板的半径要跟着内缩量一起收。
inline CxPixelRoundMetrics cxConcentricInnerMetrics(
    const CxPixelRoundMetrics& outer,
    float inset) {
    CxPixelRoundMetrics inner;
    inner.pixelUnit = outer.pixelUnit;
    inner.cornerRadius = std::max(inner.pixelUnit * 0.5f, outer.cornerRadius - inset);
    inner.steps = std::max(1, static_cast<int>(std::round(inner.cornerRadius / inner.pixelUnit)));
    inner.cornerRadius = inner.pixelUnit * static_cast<float>(inner.steps);
    return inner;
}

// 圆角内剩下的平直区域：渐变和高光只画在这里，圆角交给圆角填充。
inline void cxFlatInteriorExtents(
    float innerHalfWidth,
    float innerHalfHeight,
    const CxPixelRoundMetrics& metrics,
    float& flatHalfWidth,
    float& flatHalfHeight) {
    const float cornerInset = metrics.cornerRadius + kCxSeamOverlap;
    flatHalfWidth = std::max(0.0f, innerHalfWidth - cornerInset);
    flatHalfHeight = std::max(0.0f, innerHalfHeight - cornerInset);
}

inline void cxDrawAlphaBar(
    d2::Renderer2D& renderer,
    float aspect,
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
        aspect,
        color.r,
        color.g,
        color.b,
        alpha);
}

inline void cxDrawSolidBar(
    d2::Renderer2D& renderer,
    float aspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color) {
    if (halfWidth <= 0.0f || halfHeight <= 0.0f) {
        return;
    }
    renderer.drawRect(centerX, centerY, halfWidth, halfHeight, aspect, color.r, color.g, color.b);
}

inline void cxDrawFilledBar(
    d2::Renderer2D& renderer,
    float aspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color,
    float alpha) {
    if (alpha >= 0.999f) {
        cxDrawSolidBar(renderer, aspect, centerX, centerY, halfWidth, halfHeight, color);
    } else {
        cxDrawAlphaBar(renderer, aspect, centerX, centerY, halfWidth, halfHeight, color, alpha);
    }
}

inline void cxDrawPixelRoundCornerGrid(
    d2::Renderer2D& renderer,
    float aspect,
    float cornerX,
    float cornerY,
    float signX,
    float signY,
    const CxPixelRoundMetrics& metrics,
    const Color& color,
    float alpha) {
    const float px = metrics.pixelUnit;
    if (px <= 0.0f || metrics.steps <= 0) {
        return;
    }
    const float cellHalf = px * 0.5f + kCxSeamOverlap * 0.5f;
    for (int row = 0; row < metrics.steps; ++row) {
        const int firstFilledCol = metrics.steps - row - 1;
        for (int col = firstFilledCol; col < metrics.steps; ++col) {
            const float cellCenterX = cornerX + signX * (px * (static_cast<float>(col) + 0.5f));
            const float cellCenterY = cornerY + signY * (px * (static_cast<float>(row) + 0.5f));
            cxDrawFilledBar(
                renderer, aspect, cellCenterX, cellCenterY, cellHalf, cellHalf, color, alpha);
        }
    }
}

// 像素圆角填充：核心矩形 + 四条边带 + 四角像素格。
inline void cxDrawPixelRoundFill(
    d2::Renderer2D& renderer,
    float aspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color,
    float alpha,
    const CxPixelRoundMetrics* metricsOverride = nullptr) {
    if (halfWidth <= 0.0f || halfHeight <= 0.0f) {
        return;
    }

    const CxPixelRoundMetrics metrics = metricsOverride != nullptr
        ? *metricsOverride
        : cxPixelRoundMetrics(halfWidth, halfHeight);
    const float radius = metrics.cornerRadius;
    if (radius <= 0.0f) {
        cxDrawFilledBar(renderer, aspect, centerX, centerY, halfWidth, halfHeight, color, alpha);
        return;
    }

    const float coreHalfWidth = std::max(0.0f, halfWidth - radius);
    const float coreHalfHeight = std::max(0.0f, halfHeight - radius);
    const float edgeHalfThickness = radius * 0.5f + kCxSeamOverlap * 0.5f;

    if (coreHalfWidth > 0.0f && coreHalfHeight > 0.0f) {
        cxDrawFilledBar(
            renderer, aspect, centerX, centerY, coreHalfWidth, coreHalfHeight, color, alpha);
    }

    if (edgeHalfThickness > 0.0f) {
        const float stripHalfWidth = coreHalfWidth + kCxSeamOverlap;
        const float stripHalfHeight = coreHalfHeight + kCxSeamOverlap;
        cxDrawFilledBar(
            renderer, aspect, centerX, centerY + halfHeight - edgeHalfThickness,
            stripHalfWidth, edgeHalfThickness, color, alpha);
        cxDrawFilledBar(
            renderer, aspect, centerX, centerY - halfHeight + edgeHalfThickness,
            stripHalfWidth, edgeHalfThickness, color, alpha);
        cxDrawFilledBar(
            renderer, aspect, centerX - halfWidth + edgeHalfThickness, centerY,
            edgeHalfThickness, stripHalfHeight, color, alpha);
        cxDrawFilledBar(
            renderer, aspect, centerX + halfWidth - edgeHalfThickness, centerY,
            edgeHalfThickness, stripHalfHeight, color, alpha);
    }

    const float left = centerX - halfWidth;
    const float right = centerX + halfWidth;
    const float top = centerY + halfHeight;
    const float bottom = centerY - halfHeight;

    cxDrawPixelRoundCornerGrid(renderer, aspect, left, top, 1.0f, -1.0f, metrics, color, alpha);
    cxDrawPixelRoundCornerGrid(renderer, aspect, right, top, -1.0f, -1.0f, metrics, color, alpha);
    cxDrawPixelRoundCornerGrid(renderer, aspect, left, bottom, 1.0f, 1.0f, metrics, color, alpha);
    cxDrawPixelRoundCornerGrid(renderer, aspect, right, bottom, -1.0f, 1.0f, metrics, color, alpha);
}

// 竖向渐变带。段数按高度自适应，短面板不会堆出一堆看不出差别的细带。
inline void cxDrawVerticalGradientBands(
    d2::Renderer2D& renderer,
    float aspect,
    float centerX,
    float bandCenterY,
    float halfWidth,
    float halfHeight,
    const Color& topColor,
    const Color& bottomColor,
    int bands,
    float topAlpha,
    float bottomAlpha) {
    if (bands <= 0 || halfWidth <= 0.0f || halfHeight <= 0.0f) {
        return;
    }
    const int maxBands = std::max(3, static_cast<int>(std::ceil(halfHeight * 2.0f / 0.006f)));
    const int effectiveBands = std::min(bands, maxBands);
    const float bandHalfHeight = halfHeight / static_cast<float>(effectiveBands);
    for (int band = 0; band < effectiveBands; ++band) {
        const float t = (static_cast<float>(band) + 0.5f) / static_cast<float>(effectiveBands);
        const Color color = cxLerpColor(topColor, bottomColor, t);
        const float alpha = topAlpha + (bottomAlpha - topAlpha) * t;
        // 每条带铺满 2×bandHalfHeight，步进也必须是整条带高。
        const float y = bandCenterY + halfHeight
            - 2.0f * bandHalfHeight * (static_cast<float>(band) + 0.5f);
        cxDrawAlphaBar(renderer, aspect, centerX, y, halfWidth, bandHalfHeight, color, alpha);
    }
}

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
