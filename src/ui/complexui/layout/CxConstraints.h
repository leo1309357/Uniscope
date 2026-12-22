/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_COMPLEXUI_LAYOUT_CX_CONSTRAINTS_H
#define UNISCOPE_COMPLEXUI_LAYOUT_CX_CONSTRAINTS_H

#include "CxAnchorLayout.h"

namespace uniscope::complexui {

enum class CxFlexDirection {
    Column,
    Row
};

enum class CxAlign {
    Start,
    Center,
    End,
    Stretch
};

struct CxConstraints {
    float minWidth = 0.0f;
    float minHeight = 0.0f;
    float maxWidth = 0.0f;
    float maxHeight = 0.0f;
    float paddingLeft = 0.0f;
    float paddingRight = 0.0f;
    float paddingTop = 0.0f;
    float paddingBottom = 0.0f;
    float gap = 0.0f;
    float flexGrow = 0.0f;
    float flexShrink = 1.0f;
    float flexBasis = 0.0f;
    float widthPercent = 0.0f;
    float heightPercent = 0.0f;
    CxFlexDirection direction = CxFlexDirection::Column;
    CxAlign align = CxAlign::Start;
    CxAlign crossAlign = CxAlign::Stretch;
    bool wrap = false;

    // Anchor 定位（互斥于 flex 流）：设置后该孩子不参与父容器的 flex 排布，
    // 而是相对父容器 bounds 按 anchor 点 + offset 定位。
    // 默认 CxAnchorPoint::None 表示不使用 anchor。
    CxAnchorPoint anchor = CxAnchorPoint::None;
    float anchorOffsetX = 0.0f;
    float anchorOffsetY = 0.0f;
};

struct CxMeasureResult {
    float width = 0.0f;
    float height = 0.0f;
};

struct MeasureContext {
    float aspect = 1.0f;
    float maxWidth = 0.0f;
    float maxHeight = 0.0f;
    float densityScale = 1.0f;
};

struct LayoutContext {
    float aspect = 1.0f;
    float densityScale = 1.0f;
};

} // namespace uniscope::complexui


// Compatibility: the framework used to live in the game's namespace.
namespace Eraphanis { namespace complexui = ::uniscope::complexui; }

#endif
