/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace uniscope::d2::physics {

struct Vec2 {
    float x = 0;
    float y = 0;
};

constexpr Vec2 operator+(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
constexpr Vec2 operator-(Vec2 a, Vec2 b) { return {a.x - b.x, a.y - b.y}; }
constexpr Vec2 operator-(Vec2 v) { return {-v.x, -v.y}; }
constexpr Vec2 operator*(Vec2 v, float s) { return {v.x * s, v.y * s}; }
constexpr float dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
constexpr float cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }
constexpr Vec2 perpendicular(Vec2 v) { return {-v.y, v.x}; }

struct Pose {
    Vec2 position{};
    float angle = 0;
};

struct Aabb {
    Vec2 min{};
    Vec2 max{};
};

class Shape {
public:
    // Each shape is a convex core with an optional rounding radius.
    static Shape circle(float radius);
    static Shape capsule(Vec2 a, Vec2 b, float radius);
    static Shape box(Vec2 half_extents);
    static Shape polygon(const std::vector<Vec2>& counterclockwise_vertices);
    static Shape segment(Vec2 a, Vec2 b);

    std::size_t vertex_count() const { return count_; }
    Vec2 vertex(std::size_t index) const { return vertices_[index]; }
    float radius() const { return radius_; }
    Shape transformed(Pose pose) const;

private:
    std::array<Vec2, 16> vertices_{};
    std::size_t count_ = 1;
    float radius_ = 0;
};

struct Manifold {
    // Normal from A toward B, even when one shape contains the other.
    Vec2 normal{};
    float separation = 0;
    std::array<Vec2, 2> points{};
    int point_count = 0;
};

struct SweepHit {
    float fraction = 1;
    Vec2 point{};
    Vec2 normal{}; // outward from the obstacle
    float penetration = 0;
    bool hit = false;
    bool initial_overlap = false;
    bool iteration_limit = false;
};

Aabb bounds(const Shape& shape, Pose pose);
Manifold contact(const Shape& a, Pose pose_a, const Shape& b, Pose pose_b);
SweepHit sweep(const Shape& a, Pose pose_a, Vec2 delta_a, float turn_a,
               const Shape& b, Pose pose_b, Vec2 delta_b = {}, float turn_b = 0);

// Exact translational slab sweep. Degenerate obstacle boxes represent fences.
SweepHit sweep_aabb(Vec2 centre, Vec2 half_extents, Vec2 delta, Aabb obstacle);

struct MoveResult {
    Vec2 position{};
    Vec2 normal{};
    bool blocked = false;
    bool initial_overlap = false;
};

using MovementQuery = std::function<SweepHit(Vec2, Vec2)>;
MoveResult move_and_slide(Vec2 origin, Vec2 delta, const MovementQuery& query,
                          float skin = 0.0002f);

class FixedClock {
public:
    static constexpr double tick_seconds = 1.0 / 60.0;
    static constexpr float substep_seconds = 1.0f / 120.0f;
    static constexpr int max_ticks_per_frame = 4;

    // Call once per frame. Paused time is discarded without modifying the remainder.
    int advance(double seconds, bool paused = false);
    double alpha() const { return remainder_ / tick_seconds; }
    double dropped_seconds() const { return dropped_seconds_; }
    std::uint64_t overload_frames() const { return overload_frames_; }
    void reset() { *this = {}; }

private:
    double remainder_ = 0;
    double dropped_seconds_ = 0;
    std::uint64_t overload_frames_ = 0;
};

template<class Tag>
struct Handle {
    std::uint32_t slot = 0;
    std::uint32_t generation = 0;
    explicit operator bool() const { return generation != 0; }
    friend bool operator==(Handle a, Handle b) {
        return a.slot == b.slot && a.generation == b.generation;
    }
    friend bool operator!=(Handle a, Handle b) { return !(a == b); }
};

using BodyId = Handle<struct BodyTag>;
using ColliderId = Handle<struct ColliderTag>;
using JointId = Handle<struct JointTag>;

enum class BodyType { Static, Kinematic, Dynamic };
struct BodyDef {
    BodyType type = BodyType::Static;
    Pose pose{};
    Vec2 velocity{};
    float angular_velocity = 0;
    float mass_override = 0;
    float linear_damping = 0;
    float angular_damping = 0;
    std::uint64_t entity = 0;
    bool fixed_rotation = false;
    bool bullet = false;
};

struct Material {
    float density = 1;
    float friction = 0.5f;
    float restitution = 0;
};

struct Filter {
    std::uint32_t category = 1;
    std::uint32_t mask = ~std::uint32_t{0};
};

struct ColliderDef {
    Shape shape = Shape::circle(0.5f);
    Pose local_pose{};
    Material material{};
    Filter filter{};
    std::uint32_t shape_slot = 0;
    bool sensor = false;
    bool swept_sensor = false;
};

struct BodyState {
    Pose previous{};
    Pose pose{};
    Vec2 velocity{};
    float angular_velocity = 0;
    float mass = 0;
    float inertia = 0;
    bool sleeping = false;
};

struct QueryFilter {
    Filter filter{};
    BodyId ignore{};
    bool include_sensors = false;
};

struct QueryHit : SweepHit {
    BodyId body{};
    ColliderId collider{};
    std::uint64_t entity = 0;
    std::uint32_t shape_slot = 0;
};

enum class EventType { ContactBegin, ContactEnd, TriggerEnter, TriggerExit, Impact, JointRemoved };
enum class EndReason { Separated, Removed, Unloaded };
struct Event {
    EventType type{};
    EndReason reason = EndReason::Separated;
    ColliderId a{};
    ColliderId b{};
    std::uint64_t entity_a = 0;
    std::uint64_t entity_b = 0;
    std::uint64_t tick = 0;
    float fraction = 0;
    Vec2 point{};
    Vec2 normal{};
    float approach_speed = 0;
    float normal_impulse = 0;
    JointId joint{};
    Material material_a{};
    Material material_b{};
};

enum class JointType { Distance, Revolute };
struct JointDef {
    JointType type = JointType::Distance;
    BodyId a{};
    BodyId b{};
    Vec2 anchor_a{};
    Vec2 anchor_b{};
    float length = 0;
    bool limit = false;
    float lower_angle = 0;
    float upper_angle = 0;
    float motor_speed = 0;
    float max_motor_torque = 0;
};

struct StepStats {
    std::size_t candidate_pairs = 0;
    std::size_t toi_limit = 0;
};

// Mutate only between ticks. Handles refer to this world, and invalidated handles
// cannot reach a newly created object placed into the same slot.
class PhysicsWorld {
public:
    explicit PhysicsWorld(Vec2 gravity = {});
    ~PhysicsWorld();
    PhysicsWorld(PhysicsWorld&&) noexcept;
    PhysicsWorld& operator=(PhysicsWorld&&) noexcept;

    BodyId create_body(const BodyDef& def);
    ColliderId create_collider(BodyId body, const ColliderDef& def);
    JointId create_joint(const JointDef& def);
    bool remove_joint(JointId id, EndReason reason = EndReason::Removed);
    bool remove_collider(ColliderId id, EndReason reason = EndReason::Removed);
    bool remove_body(BodyId id, EndReason reason = EndReason::Removed);
    bool replace_collider(ColliderId id, const ColliderDef& def);
    bool set_filter(ColliderId id, Filter filter);
    bool teleport(BodyId id, Pose pose);
    bool set_velocity(BodyId id, Vec2 velocity, float angular_velocity = 0);
    bool set_kinematic_target(BodyId id, Pose target);
    bool set_ground_friction(BodyId id, float static_coefficient, float sliding_coefficient,
                             float support_acceleration = 9.81f);
    bool apply_force(BodyId id, Vec2 force, Vec2 world_point);
    bool apply_impulse(BodyId id, Vec2 impulse, Vec2 world_point);
    bool read_pose(BodyId id, BodyState& out) const;
    void shift_origin(Vec2 offset);

    void step();
    const StepStats& stats() const;
    std::vector<Event> drain_events();
    std::vector<QueryHit> overlap(const Shape& shape, Pose pose, QueryFilter filter = {}) const;
    std::vector<QueryHit> ray_cast(Vec2 from, Vec2 delta, QueryFilter filter = {}) const;
    std::vector<QueryHit> shape_cast(const Shape& shape, Pose pose, Vec2 delta,
                                     QueryFilter filter = {}) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace uniscope::d2::physics
