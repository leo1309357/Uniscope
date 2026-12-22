/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxResponsiveLayout.h"

#include "CxMenuScreenLayout.h"
#include "CxUiScale.h"

#include <algorithm>
#include <cmath>

namespace uniscope::complexui {

namespace {

float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

// 屏幕边距的放大上限：再大就不是"面板离边更远"，而是把面板挤没了。
constexpr float kMaxScreenInset = 0.20f;
// 面板最多贴到离屏幕边缘这么近（半屏高单位）。
constexpr float kPanelScreenMargin = 0.02f;
constexpr float kPanelMaxHalfHeight = 0.98f;
// 菜单屏顶部留给"标题 / 副标题 + 页签条"的高度（半屏高单位，按档位放大）：
// 内容带的带顶从它下面开始。放大档位下这三段会抢同一段空间，宁可内容少几行
// （行数由 menuVisibleRowCapacity 回答），也不让标题压在页签上。
constexpr float kMenuTopStackUnits = 0.282f;

CxResponsiveMetrics computeMetrics(float aspect, float uiScale) {
    CxResponsiveMetrics metrics;
    metrics.aspect = aspect;
    metrics.breakpoint = CxResponsiveLayout::breakpointForAspect(aspect);
    metrics.uiScale = std::clamp(uiScale, CxUiScale::kMinFactor, CxUiScale::kMaxFactor);
    const float s = metrics.uiScale;

    float compactToStandard = 0.0f;
    float standardToWide = 0.0f;
    float wideToUltra = 0.0f;

    if (aspect < 1.4f) {
        compactToStandard = 0.0f;
    } else if (aspect < 1.8f) {
        compactToStandard = (aspect - 1.4f) / 0.4f;
    } else if (aspect < 2.4f) {
        compactToStandard = 1.0f;
        standardToWide = (aspect - 1.8f) / 0.6f;
    } else {
        compactToStandard = 1.0f;
        standardToWide = 1.0f;
        wideToUltra = std::min(1.0f, (aspect - 2.4f) / 0.8f);
    }

    const float baseSideInset = lerp(0.045f, lerp(0.035f, lerp(0.028f, 0.022f, wideToUltra), standardToWide), compactToStandard);
    const float baseMenuPanelHalfWidth = lerp(0.78f, lerp(0.92f, lerp(0.96f, 0.98f, wideToUltra), standardToWide), compactToStandard);
    const float baseMainMenuPanelHalfWidth = lerp(0.72f, lerp(0.76f, lerp(0.80f, 0.82f, wideToUltra), standardToWide), compactToStandard);

    // 安全区是"屏幕陈述"：它描述屏幕边缘在哪里，不随 UI 缩放变化。
    metrics.safeHalfWidth = lerp(0.72f, lerp(0.76f, lerp(0.80f, 0.84f, wideToUltra), standardToWide), compactToStandard);
    metrics.safeHalfHeight = 0.84f;
    // 元素尺寸按档位放大；面板和边距被屏幕夹住，放大到贴边为止。
    metrics.sideInset = std::max(baseSideInset, std::min(baseSideInset * s, kMaxScreenInset));
    metrics.topInset = std::max(0.06f, std::min(0.06f * s, kMaxScreenInset));
    metrics.bottomInset = std::max(0.06f, std::min(0.06f * s, kMaxScreenInset));
    metrics.menuPanelHalfWidth = std::max(
        baseMenuPanelHalfWidth,
        std::min(baseMenuPanelHalfWidth * s, aspect - kPanelScreenMargin));
    metrics.menuPanelHalfHeight = std::max(0.86f, std::min(0.86f * s, kPanelMaxHalfHeight));
    metrics.mainMenuPanelHalfWidth = std::max(
        baseMainMenuPanelHalfWidth,
        std::min(baseMainMenuPanelHalfWidth * s, aspect - kPanelScreenMargin));
    metrics.mainMenuPanelHalfHeight = std::max(0.64f, std::min(0.64f * s, kPanelMaxHalfHeight));
    metrics.densityScale = aspect < 1.2f ? 0.92f : (aspect > 2.0f ? 1.08f : 1.0f);
    return metrics;
}

} // namespace

CxBreakpoint CxResponsiveLayout::breakpointForAspect(float aspect) {
    if (aspect < 1.4f) {
        return CxBreakpoint::Compact;
    }
    if (aspect < 1.8f) {
        return CxBreakpoint::Standard;
    }
    if (aspect < 2.4f) {
        return CxBreakpoint::Wide;
    }
    return CxBreakpoint::UltraWide;
}

CxResponsiveLayout::CxResponsiveLayout(CxResponsiveMetrics metrics)
    : metrics_(metrics) {}

const CxResponsiveLayout& CxResponsiveLayout::fromAspect(float framebufferAspect) {
    return fromAspect(framebufferAspect, CxUiScale::factor());
}

const CxResponsiveLayout& CxResponsiveLayout::fromAspect(float framebufferAspect, float uiScale) {
    // Aspect and the UI scale are frame-stable: dozens of widgets ask per
    // frame, so remember the last answer. The inverted comparisons also treat
    // NaN as a miss.
    thread_local CxResponsiveLayout cached{computeMetrics(1.0f, 1.0f)};
    thread_local float cachedAspect = 0.0f;
    thread_local float cachedScale = 0.0f;
    thread_local bool hasCache = false;
    if (!hasCache || !(cachedAspect == framebufferAspect) || !(cachedScale == uiScale)) {
        cached = CxResponsiveLayout(computeMetrics(framebufferAspect, uiScale));
        cachedAspect = framebufferAspect;
        cachedScale = uiScale;
        hasCache = true;
    }
    return cached;
}

LayoutRect CxResponsiveLayout::anchorSlot(CxAnchor anchor, CxSlotSpec slot) const {
    // 槽位尺寸同样是"元素尺寸"：跟着 UI 缩放放大，再被安全区夹住——锚点
    // 保证它贴着屏幕该贴的那一边，缩放保证它的大小跟得上其余界面。
    const float halfWidth =
        std::min(metrics_.safeHalfWidth * slot.halfWidthNorm * metrics_.uiScale, metrics_.safeHalfWidth);
    const float halfHeight =
        std::min(metrics_.safeHalfHeight * slot.halfHeightNorm * metrics_.uiScale, metrics_.safeHalfHeight);
    const float leftEdge = -metrics_.safeHalfWidth + metrics_.sideInset;
    const float rightEdge = metrics_.safeHalfWidth - metrics_.sideInset;
    const float topEdge = metrics_.safeHalfHeight - metrics_.topInset;
    const float bottomEdge = -metrics_.safeHalfHeight + metrics_.bottomInset;

    switch (anchor) {
    case CxAnchor::TopLeft:
        return {leftEdge + halfWidth, topEdge - halfHeight, halfWidth, halfHeight};
    case CxAnchor::TopRight:
        return {rightEdge - halfWidth, topEdge - halfHeight, halfWidth, halfHeight};
    case CxAnchor::BottomCenter:
        return {0.0f, bottomEdge + halfHeight, halfWidth, halfHeight};
    case CxAnchor::TopCenter:
        return {0.0f, topEdge - halfHeight, halfWidth, halfHeight};
    case CxAnchor::CenterModal:
        return {0.0f, 0.0f, metrics_.menuPanelHalfWidth * 0.92f, metrics_.menuPanelHalfHeight * 0.90f};
    }
    return {0.0f, 0.0f, halfWidth, halfHeight};
}

LayoutRect CxResponsiveLayout::menuPanel() const {
    return {0.0f, 0.0f, metrics_.menuPanelHalfWidth, metrics_.menuPanelHalfHeight};
}

LayoutRect CxResponsiveLayout::mainMenuPanel() const {
    return {0.0f, 0.0f, metrics_.mainMenuPanelHalfWidth, metrics_.mainMenuPanelHalfHeight};
}

LayoutRect CxResponsiveLayout::fitMenuPanel(const LayoutRect& contentBounds, float padHalfX, float padHalfY) const {
    return {
        contentBounds.centerX,
        contentBounds.centerY,
        std::min(metrics_.menuPanelHalfWidth, contentBounds.halfWidth + padHalfX),
        std::min(metrics_.menuPanelHalfHeight, contentBounds.halfHeight + padHalfY),
    };
}

CxMenuContentBand CxResponsiveLayout::menuContentBand() const {
    CxMenuContentBand band;
    band.top = CxMenuScreenLayout::kContentTop;
    band.bottom = CxMenuScreenLayout::kContentBottom;

    switch (metrics_.breakpoint) {
    case CxBreakpoint::Compact:
        band.top = 0.40f;
        band.bottom = -0.52f;
        break;
    case CxBreakpoint::UltraWide:
        band.top = 0.40f;
        band.bottom = -0.52f;
        break;
    default:
        break;
    }

    // 内容带随 UI 缩放一起长高，但不越出屏幕：放大后一屏放不下几行，行数由
    // menuVisibleRowCapacity() 回答，内容改成滚动。
    return scaledMenuBand(band.top, band.bottom);
}

float CxResponsiveLayout::menuScreenY(float baseY) const {
    return std::clamp(baseY * metrics_.uiScale, -0.94f, 0.94f);
}

CxMenuContentBand CxResponsiveLayout::scaledMenuBand(float contentTop, float contentBottom) const {
    CxMenuContentBand band;
    const float s = metrics_.uiScale;
    // 带顶往下长、带底往上长；越出屏幕之前停住，剩下的交给滚动。
    band.top = std::max(contentTop, std::min(contentTop * s, 0.92f));
    band.bottom = std::min(contentBottom, std::max(contentBottom * s, -0.92f));
    // 屏幕顶部交给标题和页签：放大档位下它们也要同样的空间，内容带顶从它们
    // 下面开始，三段各就各位。
    const float topReserve = 0.94f - kMenuTopStackUnits * s;
    band.top = std::min(band.top, std::max(band.bottom, topReserve));
    return band;
}

int CxResponsiveLayout::menuVisibleRowCapacity() const {
    const CxMenuContentBand band = menuContentBand();
    return menuVisibleRowCapacity(band.top, band.bottom);
}

int CxResponsiveLayout::menuVisibleRowCapacity(float contentTop, float contentBottom) const {
    const float bandHeight = contentTop - contentBottom;
    const float density = metrics_.densityScale;
    // 行距下限跟着 UI 缩放走：元素放大一档，同一块内容带里能排下的行就少
    // 一档，滚动窗口自然收紧。
    const float minRowPitch = (0.062f / density) * metrics_.uiScale;
    return std::max(1, static_cast<int>(std::floor(bandHeight / minRowPitch)) + 1);
}

namespace {

float menuRowHalfHeight(float rowGap, float density, float uiScale) {
    const float maxHalfHeight = 0.050f * density * uiScale;
    const float minHalfHeight = (0.028f / density) * uiScale;
    if (rowGap <= 0.0f) {
        return maxHalfHeight;
    }
    // 行不能重叠：行半高最多是行距的一半。放大档位把"最小行高"顶到行距以上
    // 时，让位的是行高而不是不重叠——文字字号另有自己的刻度，行挤一点仍然
    // 完整可读。
    const float nonOverlapHalfHeight = rowGap * 0.5f;
    return std::clamp(
        rowGap * 0.44f,
        std::min(minHalfHeight, nonOverlapHalfHeight),
        std::min(maxHalfHeight, nonOverlapHalfHeight));
}

} // namespace

LayoutRect CxResponsiveLayout::menuDualRow(int index, int count, float contentTop, float contentBottom) const {
    const float band = contentTop - contentBottom;
    const float density = metrics_.densityScale;
    const float s = metrics_.uiScale;
    const float rowGap = count > 1
        ? std::min(0.18f * density * s, band / static_cast<float>(count - 1))
        : 0.0f;
    const float rowHalfHeight =
        std::min(0.082f * density * s, std::max((0.065f / density) * s, rowGap * 0.48f));
    const float y = count > 1 ? contentTop - rowGap * static_cast<float>(index) : 0.0f;
    return {0.0f, y, metrics_.menuPanelHalfWidth - 0.18f * s, rowHalfHeight};
}

LayoutRect CxResponsiveLayout::menuDualRow(int index, int count) const {
    const CxMenuContentBand band = menuContentBand();
    return menuDualRow(index, count, band.top, band.bottom);
}

LayoutRect CxResponsiveLayout::menuRow(int index, int count, float contentTop, float contentBottom) const {
    const float band = contentTop - contentBottom;
    const float density = metrics_.densityScale;
    const float s = metrics_.uiScale;
    const float rowGap = count > 1
        ? std::min(0.13f * density * s, band / static_cast<float>(count - 1))
        : 0.0f;
    const float rowHalfHeight = menuRowHalfHeight(rowGap, density, s);
    const float y = count > 1 ? contentTop - rowGap * static_cast<float>(index) : 0.0f;
    return {0.0f, y, metrics_.menuPanelHalfWidth - 0.18f * s, rowHalfHeight};
}

LayoutRect CxResponsiveLayout::menuRow(int index, int count) const {
    const CxMenuContentBand band = menuContentBand();
    return menuRow(index, count, band.top, band.bottom);
}

LayoutRect CxResponsiveLayout::menuTab(int index, int tabCount) const {
    const float s = metrics_.uiScale;
    const float tabHalfHeight = 0.046f * metrics_.densityScale * s;
    // 页签条贴在内容带上方。档位放大时它离内容带的距离有上限（0.20），否则
    // 页签会一路顶到上面那行标题上。
    const float gap = std::min(0.174f * s, 0.20f);
    const float tabY = std::min(
        (metrics_.breakpoint == CxBreakpoint::Compact ? 0.58f : 0.60f) * s,
        menuContentBand().top + tabHalfHeight + gap);
    const float tabBandHalfWidth =
        std::max(0.10f, metrics_.menuPanelHalfWidth - 0.13f * s);
    const float tabStep = tabCount > 1 ? (tabBandHalfWidth * 2.0f) / static_cast<float>(tabCount) : 0.0f;
    const float tabHalfWidth = std::min(0.17f * metrics_.densityScale * s, tabStep * 0.43f);
    const float x = -tabBandHalfWidth + tabStep * (static_cast<float>(index) + 0.5f);
    return {x, tabY, tabHalfWidth, tabHalfHeight};
}

} // namespace uniscope::complexui
