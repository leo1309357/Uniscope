/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LAYOUT_CX_RESPONSIVE_LAYOUT_H
#define UNISCOPE_COMPLEXUI_LAYOUT_CX_RESPONSIVE_LAYOUT_H

#include "../CxLayoutRect.h"

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

struct Theme;

enum class CxBreakpoint {
    Compact,
    Standard,
    Wide,
    UltraWide
};

enum class CxAnchor {
    TopLeft,
    TopRight,
    BottomCenter,
    TopCenter,
    CenterModal
};

struct CxSlotSpec {
    float halfWidthNorm = 0.26f;
    float halfHeightNorm = 0.10f;
};

struct CxMenuContentBand {
    float top = 0.38f;
    float bottom = -0.50f;
};

struct CxResponsiveMetrics {
    float aspect = 1.0f;
    CxBreakpoint breakpoint = CxBreakpoint::Standard;
    float densityScale = 1.0f;
    // 用户选的 UI 缩放乘数（见 CxUiScale）。所有"元素尺寸"读数都已经乘过
    // 它：这里是只读的事实，调用方不需要再乘一次。1 = 既有外观。
    float uiScale = 1.0f;
    float safeHalfWidth = 0.72f;
    float safeHalfHeight = 0.84f;
    float sideInset = 0.04f;
    float topInset = 0.06f;
    float bottomInset = 0.06f;
    float menuPanelHalfWidth = 0.78f;
    float menuPanelHalfHeight = 0.86f;
    float mainMenuPanelHalfWidth = 0.72f;
    float mainMenuPanelHalfHeight = 0.64f;

    // 元素刻度：宽高比密度 × 用户档位。给"面板内部按密度推导尺寸/字号"
    // 的地方用（侧栏面板、播放器、日志板），这样它们和主面板一起缩放。
    float elementScale() const { return densityScale * uiScale; }
};

class CxResponsiveLayout {
public:
    // Returns the shared, cached layout for the given framebuffer aspect.
    //
    // The result is a reference, not a copy: the metrics are read through a
    // reference in a lot of places (fromAspect(x).metrics()), and a by-value
    // return made every one of those references dangle - the temporary died
    // at the end of the expression and the reads that followed picked up
    // whatever the stack held. That is how the main menu title and subtitle
    // ended up with a random scale, and sometimes with a NaN that took the
    // whole panel layout (and with it every button hit test) with it.
    //
    // The cache is per thread, and callers that need a stable snapshot keep
    // their own copy (const CxResponsiveLayout layout = fromAspect(...)).
    //
    // The overload without a scale uses the frame's UI scale (CxUiScale::factor(),
    // 1 unless the host began a frame); the explicit one is for callers that
    // hold their own factor.
    static const CxResponsiveLayout& fromAspect(float framebufferAspect);
    static const CxResponsiveLayout& fromAspect(float framebufferAspect, float uiScale);
    static CxBreakpoint breakpointForAspect(float aspect);

    const CxResponsiveMetrics& metrics() const { return metrics_; }

    LayoutRect anchorSlot(CxAnchor anchor, CxSlotSpec slot) const;
    LayoutRect menuPanel() const;
    LayoutRect mainMenuPanel() const;
    LayoutRect fitMenuPanel(const LayoutRect& contentBounds, float padHalfX, float padHalfY) const;
    CxMenuContentBand menuContentBand() const;
    // CxMenuScreenLayout 的固定槽位（标题 / 内容带 / 页脚）在"当前 UI 档位"下
    // 的版本：整体按档位放大，并被屏幕夹住（±0.94）。菜单屏的每一处固定 y 都
    // 从这两个读数取，放大时一起走，不会各自漂移。
    float menuScreenY(float baseY) const;
    CxMenuContentBand scaledMenuBand(float contentTop, float contentBottom) const;
    int menuVisibleRowCapacity() const;
    // 指定内容带里放得下的行数：行距下限同样跟着档位收紧。
    int menuVisibleRowCapacity(float contentTop, float contentBottom) const;
    LayoutRect menuRow(int index, int count, float contentTop, float contentBottom) const;
    LayoutRect menuRow(int index, int count) const;
    LayoutRect menuDualRow(int index, int count, float contentTop, float contentBottom) const;
    LayoutRect menuDualRow(int index, int count) const;
    LayoutRect menuTab(int index, int tabCount) const;
private:
    explicit CxResponsiveLayout(CxResponsiveMetrics metrics);

    CxResponsiveMetrics metrics_;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
