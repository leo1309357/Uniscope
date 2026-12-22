/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_HUD_CX_HUD_DRAW_H
#define UNISCOPE_COMPLEXUI_HUD_CX_HUD_DRAW_H

#include "../theme/CxTheme.h"
#include "../CxLayoutRect.h"
#include "uniscope/d2/Geometry.h"
#include "../CxInput.h"

#include <string>
#include <optional>

#include "uniscope/d2/TextTypes.h"
#include "uniscope/d2/FontTypes.h"

namespace uniscope::d2 {
class Renderer2D;
}


namespace uniscope::complexui {

Color hudFractionColor(float fraction, const Theme& theme);

// HUD 共用面板材质和边线，使用低饱和半透明底色。
void drawHudPlate(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    float alpha = 0.62f);

void drawHudWell(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    float alpha = 0.72f);

// 选中槽位以主题色填充和左侧短线标记。
void drawHudSlotCell(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    bool occupied,
    bool selected,
    bool hovered);

// 槽位分类边框：绘制在格子内缘，不改变命中区或床面尺寸。
void drawHudSlotBorder(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const LayoutRect& bounds,
    const Color& color,
    float alpha = 0.82f);

// 游戏内页签使用与槽位相同的状态标记。
void drawHudTabCell(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const Theme& theme,
    const LayoutRect& bounds,
    bool selected,
    bool hovered);

void drawHudRect(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const Color& color);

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
    std::optional<d2::FontRole> role = std::nullopt);

int hudWrappedLineCount(
    const d2::Renderer2D& renderer,
    const std::string& text,
    float scale,
    float maxWidth);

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
    const Color& color);

void drawHudSectionHeader(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float anchorX,
    float topY,
    float width,
    const std::string& label,
    float scale,
    d2::TextAlign align,
    const Theme& theme);

// Two-phase variants for batched HUD submission: all Rects calls go inside
// a beginRectBatch()/flushRectBatch() scope, all Texts calls inside a
// beginTextBatch()/endTextBatch() scope. Texts always paint after rects,
// which matches the widgets' internal order (labels sit on their own bars).
void drawHudSectionHeaderRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float anchorX,
    float topY,
    float width,
    float scale,
    d2::TextAlign align,
    const Theme& theme);
void drawHudSectionHeaderTexts(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float anchorX,
    float topY,
    float width,
    const std::string& label,
    float scale,
    d2::TextAlign align,
    const Theme& theme);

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
    const Theme& theme);

void drawHudHorizontalBar(
    d2::Renderer2D& renderer,
    float x,
    float y,
    float halfWidth,
    float halfHeight,
    float fraction,
    float framebufferAspect,
    const Theme& theme);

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
    const Theme& theme);
void drawHudHeroMeterRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float topY,
    float rowWidth,
    float fraction,
    float scale,
    const Theme& theme);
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
    const Theme& theme);
void drawHudMetricRowRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float labelX,
    float topY,
    float rowWidth,
    float fraction,
    float scale,
    const Theme& theme);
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
    const Theme& theme);

float hudMetricRowHeight(const d2::Renderer2D& renderer, float scale);
float hudHeroMeterHeight(const d2::Renderer2D& renderer, float scale);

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
    const Theme& theme);

float hudStatusBlockHeight(const d2::Renderer2D& renderer, float scale);
float hudStatusBlockHeight(
    const d2::Renderer2D& renderer,
    float scale,
    const std::string& value,
    float width);

void drawHudBanner(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const d2::Rect& viewport,
    float centerY,
    float scale,
    const std::string& title,
    const Theme& theme);
void drawHudBannerRects(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const d2::Rect& viewport,
    float centerY,
    const Theme& theme);
void drawHudBannerTexts(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    const d2::Rect& viewport,
    float centerY,
    float scale,
    const std::string& title,
    const Theme& theme);

void drawHudCaption(
    d2::Renderer2D& renderer,
    float framebufferAspect,
    float centerX,
    float y,
    float scale,
    float maxWidth,
    const std::string& text,
    const Color& color);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
