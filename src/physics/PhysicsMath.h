/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#pragma once

#include "uniscope/d2/physics/PhysicsWorld.h"

#include <algorithm>
#include <cmath>

namespace uniscope::d2::physics::detail {

inline bool finite(Vec2 v) { return std::isfinite(v.x) && std::isfinite(v.y); }
inline bool finite(Pose p) { return finite(p.position) && std::isfinite(p.angle); }
inline float length(Vec2 v) { return std::hypot(v.x, v.y); }
inline Vec2 rotate(Vec2 v, float angle) {
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    return {c * v.x - s * v.y, s * v.x + c * v.y};
}
inline Pose transform(Pose outer, Pose inner) {
    return {outer.position + rotate(inner.position, outer.angle), outer.angle + inner.angle};
}
inline bool intersects(Aabb a, Aabb b) {
    return a.min.x <= b.max.x && a.max.x >= b.min.x
        && a.min.y <= b.max.y && a.max.y >= b.min.y;
}
inline Vec2 min(Vec2 a, Vec2 b) { return {std::min(a.x, b.x), std::min(a.y, b.y)}; }
inline Vec2 max(Vec2 a, Vec2 b) { return {std::max(a.x, b.x), std::max(a.y, b.y)}; }
inline Aabb join(Aabb a, Aabb b) { return {min(a.min, b.min), max(a.max, b.max)}; }
inline Aabb expand(Aabb a, float amount) {
    const Vec2 r{amount, amount};
    return {a.min - r, a.max + r};
}
inline float radius_about(const Shape& shape, Vec2 origin = {}) {
    float result = 0;
    for (std::size_t i = 0; i < shape.vertex_count(); ++i) {
        result = std::max(result, length(shape.vertex(i) - origin));
    }
    return result + shape.radius();
}
inline bool matches(Filter a, Filter b) {
    return (a.mask & b.category) != 0 && (b.mask & a.category) != 0;
}

} // namespace uniscope::d2::physics::detail
