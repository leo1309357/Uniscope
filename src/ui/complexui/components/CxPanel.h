/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_COMPONENTS_CX_PANEL_H
#define UNISCOPE_COMPLEXUI_COMPONENTS_CX_PANEL_H

#include "../CxComponent.h"

namespace uniscope::complexui {

enum class CxPanelStyle {
    Standard,
    Hero,
    // PUI 面板：游戏内浮层（物品栏、控制台）。安静表面——半透明烟灰、
    // 没有落影、只有顶部受光与底部背光细棱。它浮在会动的世界上，
    // 不能像菜单面板那样是一块"放在桌上的漆板"。
    Playing,
};

class CxPanel final : public CxComponent {
public:
    void setStyle(CxPanelStyle style) { style_ = style; }
    CxPanelStyle style() const { return style_; }

    // PUI 面板的不透明度：HUD 要压住场景但不能糊住场景。
    void setPlayingAlpha(float alpha) { playingAlpha_ = alpha; }
    float playingAlpha() const { return playingAlpha_; }

    void render(const RenderContext& ctx) const override;
    bool hitTest(d2::Vec2 point) const override;

private:
    CxPanelStyle style_ = CxPanelStyle::Standard;
    float playingAlpha_ = 0.72f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
