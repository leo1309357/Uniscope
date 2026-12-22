/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_HUD_CX_HUD_STYLE_H
#define UNISCOPE_COMPLEXUI_HUD_CX_HUD_STYLE_H

namespace uniscope::complexui {

// HUD design tokens: spacing, opacity, and line weights shared by gameplay chrome.
namespace hudstyle {

constexpr float kTrackAlpha = 0.92f;
constexpr float kHairlineAlpha = 0.76f;
constexpr float kAccentRuleAlpha = 0.94f;
constexpr float kTextShadowOffset = 0.0012f;

constexpr float kHairline = 0.0016f;
constexpr float kAccentRule = 0.0022f;
constexpr float kCornerArm = 0.042f;
constexpr float kCornerThick = 0.0024f;
constexpr float kBarHeight = 0.0052f;
constexpr float kHeroBarHeight = 0.0072f;
constexpr float kSectionGap = 0.010f;
constexpr float kRailInset = 0.014f;
} // namespace hudstyle

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
