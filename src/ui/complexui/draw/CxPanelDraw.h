/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_DRAW_CX_PANEL_DRAW_H
#define UNISCOPE_COMPLEXUI_DRAW_CX_PANEL_DRAW_H

#include "../CxLayoutRect.h"
#include "../theme/CxTheme.h"

#include "uniscope/d2/TextTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

// 菜单、存档、设置和下拉列表共用的面板。
void drawCxPanel(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds);

// 更新日志等浮层使用的半透明面板。
void drawCxTranslucentPanel(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    float alpha = 0.58f,
    int framebufferWidth = 0,
    int framebufferHeight = 0);

// 主面板以顶端短线标出层级。
void drawCxHeroPanel(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    int framebufferWidth = 0,
    int framebufferHeight = 0);

// ---- 交互元件 ----

enum class CxButtonState {
    Rest,
    Hover,
    Pressed,
};

// `press` 是按下动画进度，`strength` 是表面强度。两者范围都是 0..1。
void drawCxButtonPlate(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    CxButtonState state,
    float press = 0.0f,
    bool focused = false,
    float strength = 1.0f);

enum class CxSlotLayer {
    Menu,
    Hud,
};

void drawCxSlotCell(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    bool occupied,
    bool selected,
    bool hovered,
    CxSlotLayer layer = CxSlotLayer::Menu);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
