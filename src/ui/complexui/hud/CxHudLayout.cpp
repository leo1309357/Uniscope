/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxHudLayout.h"

#include "../layout/CxUiScale.h"

#include "../../../gfx/Renderer2D.h"
#include "../../../gfx/SdfFont.h"

#include <algorithm>

namespace uniscope::complexui {

namespace {

// 基准字号：不含用户档位。公开的 hudTextScale() 才是"这一帧该用多大"。
float hudBaseTextScale(float framebufferAspect) {
    if (framebufferAspect < 1.20f) {
        return 0.0068f;
    }
    if (framebufferAspect > 1.70f) {
        return 0.0088f;
    }
    return 0.0078f;
}

// HUD 边条最多各占屏幕的这么多，避免"最大"档把玩法视口挤成一条缝。
constexpr float kMaxHudVerticalThickness = 0.32f;

} // namespace

float hudTextScale(float framebufferAspect) {
    // HUD 文字是"组件元素"的一部分：跟着用户选的 UI 缩放一起放大。
    return hudBaseTextScale(framebufferAspect) * CxUiScale::factor();
}

float hudTextHeight(const d2::Renderer2D* renderer, float scale) {
    if (renderer != nullptr) {
        return renderer->measureText("Ay", scale).height;
    }
    return d2::SdfFont::estimatedLineHeight(scale);
}

float hudTextHeight(float scale) {
    return d2::SdfFont::estimatedLineHeight(scale);
}

float hudSideThickness(float framebufferAspect) {
    const float base = std::clamp(framebufferAspect * 0.18f, 0.23f, 0.38f);
    return std::min(base * CxUiScale::factor(), framebufferAspect * 0.45f);
}

float hudTopThickness(float framebufferAspect) {
    const float s = CxUiScale::factor();
    const float scale = hudBaseTextScale(framebufferAspect);
    // 内边距跟着档位，文字行高由 hudTextScale() 自己长（它已经乘过档位）：
    // 再乘一次整条边条就是把文字那部分算两遍，边条会白白吃掉玩法视口。
    const float padding = (0.034f + 0.030f + 0.038f) * s;
    const float base = padding
        + hudTextHeight(nullptr, scale * 1.08f * s)
        + hudTextHeight(nullptr, scale * s);
    return std::min(base, kMaxHudVerticalThickness);
}

float hudBottomThickness(float framebufferAspect) {
    const float s = CxUiScale::factor();
    const float scale = hudBaseTextScale(framebufferAspect) * 0.88f;
    const float padding = (0.042f + 0.038f) * s;
    const float base = padding + hudTextHeight(nullptr, scale * s);
    return std::min(base, kMaxHudVerticalThickness);
}

} // namespace uniscope::complexui
