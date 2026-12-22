/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#include "CxCollisionShape.h"

#include <cmath>

namespace uniscope::complexui {

bool layoutRectContains(const LayoutRect& rect, d2::Vec2 point) {
    return point.x >= rect.centerX - rect.halfWidth
        && point.x <= rect.centerX + rect.halfWidth
        && point.y >= rect.centerY - rect.halfHeight
        && point.y <= rect.centerY + rect.halfHeight;
}

CxAabbShape::CxAabbShape(LayoutRect rect)
    : rect_(rect) {}

bool CxAabbShape::contains(d2::Vec2 point) const {
    return layoutRectContains(rect_, point);
}

LayoutRect CxAabbShape::bounds() const {
    return rect_;
}

bool CxAabbShape::tryResetBounds(const LayoutRect& rect) {
    rect_ = rect;
    return true;
}

CxCircleShape::CxCircleShape(float centerX, float centerY, float radius)
    : centerX_(centerX),
      centerY_(centerY),
      radius_(radius) {}

bool CxCircleShape::contains(d2::Vec2 point) const {
    const float dx = point.x - centerX_;
    const float dy = point.y - centerY_;
    return (dx * dx + dy * dy) <= radius_ * radius_;
}

LayoutRect CxCircleShape::bounds() const {
    return {centerX_, centerY_, radius_, radius_};
}

CxRoundedRectShape::CxRoundedRectShape(LayoutRect rect, float cornerRadius)
    : rect_(rect),
      cornerRadius_(cornerRadius) {}

bool CxRoundedRectShape::contains(d2::Vec2 point) const {
    if (!layoutRectContains(rect_, point)) {
        return false;
    }

    const float left = rect_.centerX - rect_.halfWidth;
    const float right = rect_.centerX + rect_.halfWidth;
    const float bottom = rect_.centerY - rect_.halfHeight;
    const float top = rect_.centerY + rect_.halfHeight;
    const float r = std::min(cornerRadius_, std::min(rect_.halfWidth, rect_.halfHeight));

    auto inCorner = [&](float cornerX, float cornerY) {
        const float dx = point.x - cornerX;
        const float dy = point.y - cornerY;
        return (dx * dx + dy * dy) <= r * r;
    };

    if (point.x < left + r && point.y > top - r) {
        return inCorner(left + r, top - r);
    }
    if (point.x > right - r && point.y > top - r) {
        return inCorner(right - r, top - r);
    }
    if (point.x < left + r && point.y < bottom + r) {
        return inCorner(left + r, bottom + r);
    }
    if (point.x > right - r && point.y < bottom + r) {
        return inCorner(right - r, bottom + r);
    }
    return true;
}

LayoutRect CxRoundedRectShape::bounds() const {
    return rect_;
}

} // namespace uniscope::complexui
