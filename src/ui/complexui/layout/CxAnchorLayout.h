/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LAYOUT_CX_ANCHOR_LAYOUT_H
#define UNISCOPE_COMPLEXUI_LAYOUT_CX_ANCHOR_LAYOUT_H

#include "../CxTypes.h"

namespace uniscope::complexui {

enum class CxAnchorPoint {
    None,          // 不使用锚点定位（走 flex 流或默认对齐）
    TopLeft,
    TopCenter,
    TopRight,
    CenterLeft,
    Center,
    CenterRight,
    BottomLeft,
    BottomCenter,
    BottomRight
};

LayoutRect anchorChild(
    const LayoutRect& parent,
    const LayoutRect& childMeasure,
    CxAnchorPoint anchor,
    float offsetX = 0.0f,
    float offsetY = 0.0f);

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
