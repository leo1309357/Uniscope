/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#include "PhysicsMath.h"

#include <limits>
#include <stdexcept>

namespace uniscope::d2::physics {
namespace {

constexpr float kAxisEpsilon = 1e-7f;
constexpr float kSweepTolerance = 0.00005f;

struct Hull {
    std::array<Vec2, 16> vertices{};
    std::size_t size = 0;
    float radius = 0;
};

Hull hull(const Shape& shape, Pose pose, Vec2 origin) {
    Hull result;
    result.size = shape.vertex_count();
    result.radius = shape.radius();
    for (std::size_t i = 0; i < result.size; ++i) {
        result.vertices[i] = pose.position - origin + detail::rotate(shape.vertex(i), pose.angle);
    }
    return result;
}

struct Interval {
    float low;
    float high;
};

Interval project(const Hull& shape, Vec2 axis) {
    const float first = dot(shape.vertices.front(), axis);
    Interval result{first, first};
    for (std::size_t i = 1; i < shape.size; ++i) {
        const float value = dot(shape.vertices[i], axis);
        result.low = std::min(result.low, value);
        result.high = std::max(result.high, value);
    }
    return {result.low - shape.radius, result.high + shape.radius};
}

Interval supporting_edge(const Hull& shape, Vec2 normal, Vec2 tangent, float plane) {
    Interval result{std::numeric_limits<float>::infinity(), -std::numeric_limits<float>::infinity()};
    for (std::size_t i = 0; i < shape.size; ++i) {
        if (std::abs(dot(shape.vertices[i], normal) - plane) <= 0.00015f) {
            const float projection = dot(shape.vertices[i], tangent);
            result.low = std::min(result.low, projection);
            result.high = std::max(result.high, projection);
        }
    }
    return result;
}

} // namespace

Shape Shape::circle(float radius) {
    if (!std::isfinite(radius) || radius <= 0) {
        throw std::invalid_argument("circle radius must be positive and finite");
    }
    Shape shape;
    shape.radius_ = radius;
    return shape;
}

Shape Shape::segment(Vec2 a, Vec2 b) {
    if (!detail::finite(a) || !detail::finite(b) || detail::length(a - b) <= kAxisEpsilon) {
        throw std::invalid_argument("segment must have two distinct finite endpoints");
    }
    Shape shape;
    shape.count_ = 2;
    shape.vertices_[0] = a;
    shape.vertices_[1] = b;
    return shape;
}

Shape Shape::capsule(Vec2 a, Vec2 b, float radius) {
    Shape shape = segment(a, b);
    shape.radius_ = circle(radius).radius_;
    return shape;
}

Shape Shape::box(Vec2 half_extents) {
    const auto [x, y] = half_extents;
    if (!detail::finite(half_extents) || x <= 0 || y <= 0) {
        throw std::invalid_argument("box half extents must be positive and finite");
    }
    Shape shape;
    shape.count_ = 4;
    shape.vertices_ = {{{-x, -y}, {x, -y}, {x, y}, {-x, y}}};
    return shape;
}

Shape Shape::polygon(const std::vector<Vec2>& vertices) {
    Shape shape;
    if (vertices.size() < 3 || vertices.size() > shape.vertices_.size()) {
        throw std::invalid_argument("polygons require 3 to 16 vertices");
    }
    for (std::size_t i = 0; i < vertices.size(); ++i) {
        const Vec2 a = vertices[i];
        const Vec2 edge = vertices[(i + 1) % vertices.size()] - a;
        if (!detail::finite(a) || detail::length(edge) <= kAxisEpsilon) {
            throw std::invalid_argument("polygon has a degenerate edge");
        }
        for (std::size_t j = 2; j < vertices.size(); ++j) {
            if (!(cross(edge, vertices[(i + j) % vertices.size()] - a) > 0)) {
                throw std::invalid_argument("polygon must be strictly convex and counterclockwise");
            }
        }
    }
    shape.count_ = vertices.size();
    std::copy(vertices.begin(), vertices.end(), shape.vertices_.begin());
    return shape;
}

Shape Shape::transformed(Pose pose) const {
    Shape result = *this;
    for (std::size_t i = 0; i < count_; ++i) {
        result.vertices_[i] = pose.position + detail::rotate(vertices_[i], pose.angle);
    }
    return result;
}

Aabb bounds(const Shape& shape, Pose pose) {
    const Hull h = hull(shape, pose, {});
    Aabb result{h.vertices[0], h.vertices[0]};
    for (std::size_t i = 1; i < h.size; ++i) {
        result.min = detail::min(result.min, h.vertices[i]);
        result.max = detail::max(result.max, h.vertices[i]);
    }
    return detail::expand(result, h.radius);
}

Manifold contact(const Shape& a, Pose pose_a, const Shape& b, Pose pose_b) {
    const Hull first = hull(a, pose_a, pose_a.position);
    const Hull second = hull(b, pose_b, pose_a.position);
    Manifold result;
    result.separation = -std::numeric_limits<float>::infinity();
    const auto test_axis = [&](Vec2 axis) {
        const float size = detail::length(axis);
        if (size <= kAxisEpsilon) {
            return;
        }
        axis = axis * (1 / size);
        const Interval x = project(first, axis);
        const Interval y = project(second, axis);
        const float forward = y.low - x.high;
        const float backward = x.low - y.high;
        const float separation = std::max(forward, backward);
        if (separation > result.separation) {
            result.separation = separation;
            result.normal = forward >= backward ? axis : -axis;
        }
    };
    for (const Hull* shape : {&first, &second}) {
        const std::size_t edges = shape->size == 2 ? 1 : shape->size;
        for (std::size_t i = 0; i < edges; ++i) {
            const Vec2 edge = shape->vertices[(i + 1) % shape->size] - shape->vertices[i];
            test_axis(perpendicular(edge));
            if (shape->size == 2 && shape->radius == 0) {
                test_axis(edge);
            }
        }
    }
    if (first.radius > 0 || second.radius > 0 || (first.size == 1 && second.size == 1)) {
        for (std::size_t i = 0; i < first.size; ++i) {
            for (std::size_t j = 0; j < second.size; ++j) {
                test_axis(second.vertices[j] - first.vertices[i]);
            }
        }
    }
    if (!std::isfinite(result.separation)) {
        test_axis({1, 0});
    }

    const Vec2 n = result.normal;
    const Vec2 t = perpendicular(n);
    const float first_plane = project(first, n).high;
    const float second_plane = project(second, n).low;
    const Interval first_face = supporting_edge(first, n, t, first_plane - first.radius);
    const Interval second_face = supporting_edge(second, n, t, second_plane + second.radius);
    const float start = std::max(first_face.low, second_face.low);
    const float end = std::min(first_face.high, second_face.high);
    const Vec2 midpoint = pose_a.position + n * ((first_plane + second_plane) * 0.5f);
    result.points[0] = midpoint + t * ((start + end) * 0.5f);
    result.point_count = 1;
    if (end - start > 0.00015f) {
        result.points = {midpoint + t * start, midpoint + t * end};
        result.point_count = 2;
    }
    return result;
}

SweepHit sweep(const Shape& a, Pose pose_a, Vec2 delta_a, float turn_a,
               const Shape& b, Pose pose_b, Vec2 delta_b, float turn_b) {
    const Vec2 relative_delta = delta_a - delta_b;
    const float angular_bound = std::abs(turn_a) * detail::radius_about(a)
        + std::abs(turn_b) * detail::radius_about(b);
    float fraction = 0;
    Manifold manifold;
    for (int i = 0; i < 32; ++i) {
        manifold = contact(a, {pose_a.position + delta_a * fraction, pose_a.angle + turn_a * fraction},
                           b, {pose_b.position + delta_b * fraction, pose_b.angle + turn_b * fraction});
        const float closing_bound = dot(relative_delta, manifold.normal) + angular_bound;
        if (manifold.separation <= kSweepTolerance) {
            const bool overlap = fraction == 0 && manifold.separation < -kSweepTolerance;
            if (overlap || fraction > 0 || closing_bound > 0) {
                return {fraction, manifold.points[0], -manifold.normal,
                        std::max(0.0f, -manifold.separation), true, overlap, false};
            }
            return {};
        }
        if (closing_bound <= kAxisEpsilon) {
            return {};
        }
        const float next = fraction + (manifold.separation - kSweepTolerance * 0.5f) / closing_bound;
        if (next > 1) {
            return {};
        }
        fraction = next;
    }
    return {fraction, manifold.points[0], -manifold.normal, 0, true, false, true};
}

SweepHit sweep_aabb(Vec2 centre, Vec2 half_extents, Vec2 delta, Aabb obstacle) {
    const Vec2 low = obstacle.min - half_extents;
    const Vec2 high = obstacle.max + half_extents;
    const float faces[] = {centre.x - low.x, high.x - centre.x,
                           centre.y - low.y, high.y - centre.y};
    const auto nearest = std::min_element(std::begin(faces), std::end(faces));
    constexpr Vec2 normals[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    if (*nearest > 0) {
        const Vec2 normal = normals[nearest - faces];
        return {0, centre + normal * *nearest, normal, *nearest, true, true, false};
    }

    float enter = 0;
    float exit = 1;
    Vec2 normal{};
    const auto slab = [&](float p, float d, float min, float max, Vec2 axis) {
        if (d == 0) {
            return p > min && p < max;
        }
        const float first = ((d > 0 ? min : max) - p) / d;
        const float last = ((d > 0 ? max : min) - p) / d;
        if (first >= enter) {
            enter = first;
            normal = d > 0 ? -axis : axis;
        }
        exit = std::min(exit, last);
        return enter <= exit;
    };
    if (!slab(centre.x, delta.x, low.x, high.x, {1, 0})
        || !slab(centre.y, delta.y, low.y, high.y, {0, 1})
        || exit <= 0 || dot(normal, delta) >= 0) {
        return {};
    }
    const Vec2 extent{half_extents.x * normal.x, half_extents.y * normal.y};
    return {enter, centre + delta * enter - extent, normal, 0, true, false, false};
}

MoveResult move_and_slide(Vec2 origin, Vec2 delta, const MovementQuery& query, float skin) {
    MoveResult result;
    result.position = origin;
    std::array<Vec2, 4> normals{};
    std::size_t count = 0;
    for (std::size_t i = 0; i < normals.size() && dot(delta, delta) > 1e-12f; ++i) {
        const SweepHit hit = query(result.position, delta);
        if (!hit.hit) {
            result.position = result.position + delta;
            break;
        }
        result.blocked = true;
        result.normal = hit.normal;
        if (hit.initial_overlap || hit.iteration_limit) {
            result.initial_overlap = hit.initial_overlap;
            break;
        }
        const float incoming = -dot(delta, hit.normal);
        const float fraction = std::max(0.0f, hit.fraction - (incoming > 0 ? skin / incoming : 0));
        result.position = result.position + delta * fraction;
        delta = delta * (1 - fraction);
        normals[count++] = hit.normal;
        // Project the desired remainder onto the closest feasible direction.
        const auto feasible = [&](Vec2 candidate) {
            for (std::size_t j = 0; j < count; ++j) {
                if (dot(candidate, normals[j]) < -1e-6f) {
                    return false;
                }
            }
            return true;
        };
        Vec2 best{};
        float error = dot(delta, delta);
        for (std::size_t j = 0; j < count; ++j) {
            const Vec2 candidate = delta - normals[j] * dot(delta, normals[j]);
            const Vec2 difference = delta - candidate;
            const float distance = dot(difference, difference);
            if (distance < error && feasible(candidate)) {
                best = candidate;
                error = distance;
            }
        }
        delta = best;
    }
    return result;
}

int FixedClock::advance(double seconds, bool paused) {
    if (paused || !std::isfinite(seconds) || seconds <= 0) {
        return 0;
    }
    const double total = remainder_ + seconds;
    const double available = std::floor(total / tick_seconds + 1e-10);
    const int ticks = static_cast<int>(std::min<double>(available, max_ticks_per_frame));
    if (available > max_ticks_per_frame) {
        remainder_ = std::fmod(total, tick_seconds);
        if (tick_seconds - remainder_ < 1e-10) {
            remainder_ = 0;
        }
        dropped_seconds_ += total - remainder_ - ticks * tick_seconds;
        ++overload_frames_;
    } else {
        remainder_ = std::max(0.0, total - ticks * tick_seconds);
    }
    return ticks;
}

} // namespace uniscope::d2::physics
