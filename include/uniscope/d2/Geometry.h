/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 *
 * This is proprietary software. Unauthorized copying, modification,
 * or distribution is strictly prohibited.
 */

#ifndef UNISCOPE_D2_GEOMETRY_H
#define UNISCOPE_D2_GEOMETRY_H

// Plain 2D geometry shared by the engine layers and any host: a float pair,
// an axis-aligned rectangle and the 0..1 clamp. These used to live in the
// game's gameplay types; they carry no gameplay meaning, so they live in the
// engine now and the host aliases them.

#include <algorithm>

namespace uniscope::d2 {

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

inline Vec2 operator+(Vec2 left, Vec2 right) {
    return {left.x + right.x, left.y + right.y};
}

inline Vec2 operator-(Vec2 left, Vec2 right) {
    return {left.x - right.x, left.y - right.y};
}

inline Vec2 operator*(Vec2 value, float scalar) {
    return {value.x * scalar, value.y * scalar};
}

struct Rect {
    Vec2 min;
    Vec2 max;

    Vec2 center() const {
        return {(min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f};
    }

    Vec2 size() const {
        return {max.x - min.x, max.y - min.y};
    }

    Vec2 halfExtents() const {
        return {(max.x - min.x) * 0.5f, (max.y - min.y) * 0.5f};
    }

    bool contains(Vec2 point) const {
        return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y;
    }

    bool overlaps(const Rect& other) const {
        return min.x <= other.max.x
            && max.x >= other.min.x
            && min.y <= other.max.y
            && max.y >= other.min.y;
    }

    // Keeps an object's center inside the rect. When the viewport is larger
    // than the bounds the interval inverts (lo > hi), which is undefined
    // input for std::clamp and used to pin the object to a corner; an object
    // that does not fit is centered instead.
    Vec2 clampCenter(Vec2 position, Vec2 objectHalfExtents) const {
        const float loX = min.x + objectHalfExtents.x;
        const float hiX = max.x - objectHalfExtents.x;
        const float loY = min.y + objectHalfExtents.y;
        const float hiY = max.y - objectHalfExtents.y;
        return {
            loX >= hiX ? (min.x + max.x) * 0.5f : std::clamp(position.x, loX, hiX),
            loY >= hiY ? (min.y + max.y) * 0.5f : std::clamp(position.y, loY, hiY)};
    }

    static Rect fromCenter(Vec2 center, Vec2 halfExtents) {
        return {
            {center.x - halfExtents.x, center.y - halfExtents.y},
            {center.x + halfExtents.x, center.y + halfExtents.y}
        };
    }
};

inline float clamp01(float value) {
    return std::clamp(value, 0.0f, 1.0f);
}

} // namespace uniscope::d2

#endif
