/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxClipRegion.h"

#include "CxCollisionShape.h"

#include <algorithm>

namespace uniscope::complexui {

void CxClipRegion::push(const LayoutRect& clip) {
    stack_.push_back(clip);
}

void CxClipRegion::pop() {
    if (!stack_.empty()) {
        stack_.pop_back();
    }
}

bool CxClipRegion::isVisible(const LayoutRect& bounds) const {
    if (stack_.empty()) {
        return true;
    }
    const LayoutRect& clip = stack_.back();
    const float left = std::max(bounds.centerX - bounds.halfWidth, clip.centerX - clip.halfWidth);
    const float right = std::min(bounds.centerX + bounds.halfWidth, clip.centerX + clip.halfWidth);
    const float bottom = std::max(bounds.centerY - bounds.halfHeight, clip.centerY - clip.halfHeight);
    const float top = std::min(bounds.centerY + bounds.halfHeight, clip.centerY + clip.halfHeight);
    return right > left && top > bottom;
}

bool CxClipRegion::containsPoint(d2::Vec2 point) const {
    if (stack_.empty()) {
        return true;
    }
    return layoutRectContains(stack_.back(), point);
}

} // namespace uniscope::complexui
