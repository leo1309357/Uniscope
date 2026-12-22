/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxAnchorLayout.h"

namespace uniscope::complexui {

LayoutRect anchorChild(
    const LayoutRect& parent,
    const LayoutRect& childMeasure,
    CxAnchorPoint anchor,
    float offsetX,
    float offsetY) {
    if (anchor == CxAnchorPoint::None) {
        return childMeasure; // Comment translated to English.
    }
    LayoutRect result = childMeasure;
    switch (anchor) {
    case CxAnchorPoint::TopLeft:
        result.centerX = parent.centerX - parent.halfWidth + childMeasure.halfWidth + offsetX;
        result.centerY = parent.centerY + parent.halfHeight - childMeasure.halfHeight + offsetY;
        break;
    case CxAnchorPoint::TopCenter:
        result.centerX = parent.centerX + offsetX;
        result.centerY = parent.centerY + parent.halfHeight - childMeasure.halfHeight + offsetY;
        break;
    case CxAnchorPoint::TopRight:
        result.centerX = parent.centerX + parent.halfWidth - childMeasure.halfWidth + offsetX;
        result.centerY = parent.centerY + parent.halfHeight - childMeasure.halfHeight + offsetY;
        break;
    case CxAnchorPoint::CenterLeft:
        result.centerX = parent.centerX - parent.halfWidth + childMeasure.halfWidth + offsetX;
        result.centerY = parent.centerY + offsetY;
        break;
    case CxAnchorPoint::Center:
        result.centerX = parent.centerX + offsetX;
        result.centerY = parent.centerY + offsetY;
        break;
    case CxAnchorPoint::CenterRight:
        result.centerX = parent.centerX + parent.halfWidth - childMeasure.halfWidth + offsetX;
        result.centerY = parent.centerY + offsetY;
        break;
    case CxAnchorPoint::BottomLeft:
        result.centerX = parent.centerX - parent.halfWidth + childMeasure.halfWidth + offsetX;
        result.centerY = parent.centerY - parent.halfHeight + childMeasure.halfHeight + offsetY;
        break;
    case CxAnchorPoint::BottomCenter:
        result.centerX = parent.centerX + offsetX;
        result.centerY = parent.centerY - parent.halfHeight + childMeasure.halfHeight + offsetY;
        break;
    case CxAnchorPoint::BottomRight:
        result.centerX = parent.centerX + parent.halfWidth - childMeasure.halfWidth + offsetX;
        result.centerY = parent.centerY - parent.halfHeight + childMeasure.halfHeight + offsetY;
        break;
    }
    return result;
}

} // namespace uniscope::complexui
