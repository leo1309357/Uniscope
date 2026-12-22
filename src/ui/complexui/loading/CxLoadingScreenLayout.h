/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LOADING_LOADING_SCREEN_LAYOUT_H
#define UNISCOPE_COMPLEXUI_LOADING_LOADING_SCREEN_LAYOUT_H

#include "../layout/CxResponsiveLayout.h"

namespace uniscope::complexui {

// Vertical slots within menuPanel(), expressed as fractions of panel half-height from center.
struct CxLoadingScreenLayout {
    static constexpr float kTitleOffset = 0.52f;
    static constexpr float kClockCenterOffset = 0.02f;
    static constexpr float kStageLabelOffset = -0.36f;
    static constexpr float kPercentOffset = -0.46f;
    static constexpr float kProgressBarOffset = -0.54f;

    static constexpr float kClockRadiusWidthFactor = 0.34f;
    static constexpr float kClockRadiusHeightFactor = 0.20f;
    static constexpr float kProgressBarWidthFactor = 0.70f;
    static constexpr float kProgressBarHalfHeight = 0.0065f;

    static constexpr float kTitleScale = 0.022f;
    static constexpr float kStageScale = 0.011f;
    static constexpr float kPercentScale = 0.014f;
};

struct CxLoadingScreenSlots {
    float titleY = 0.0f;
    float clockCenterY = 0.0f;
    float clockRadius = 0.0f;
    float stageLabelY = 0.0f;
    float percentY = 0.0f;
    float progressBarY = 0.0f;
    float progressBarHalfWidth = 0.0f;
};

inline CxLoadingScreenSlots cxLoadingScreenSlots(const CxResponsiveLayout& layout) {
    const LayoutRect panel = layout.menuPanel();
    const float radiusFromWidth = panel.halfWidth * CxLoadingScreenLayout::kClockRadiusWidthFactor;
    const float radiusFromHeight = panel.halfHeight * CxLoadingScreenLayout::kClockRadiusHeightFactor;

    CxLoadingScreenSlots slots;
    slots.titleY = panel.centerY + panel.halfHeight * CxLoadingScreenLayout::kTitleOffset;
    slots.clockCenterY = panel.centerY + panel.halfHeight * CxLoadingScreenLayout::kClockCenterOffset;
    slots.clockRadius = radiusFromWidth < radiusFromHeight ? radiusFromWidth : radiusFromHeight;
    slots.stageLabelY = panel.centerY + panel.halfHeight * CxLoadingScreenLayout::kStageLabelOffset;
    slots.percentY = panel.centerY + panel.halfHeight * CxLoadingScreenLayout::kPercentOffset;
    slots.progressBarY = panel.centerY + panel.halfHeight * CxLoadingScreenLayout::kProgressBarOffset;
    slots.progressBarHalfWidth = panel.halfWidth * CxLoadingScreenLayout::kProgressBarWidthFactor;
    return slots;
}

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
