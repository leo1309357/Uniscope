/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#include "uniscope/d2/physics/PhysicsWorld.h"
#include "uniscope/d2/physics/PhysicalObject.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace uniscope::d2::physics;

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

bool near(float a, float b, float tolerance = 0.001f) {
    return std::abs(a - b) <= tolerance;
}

BodyState read(const PhysicsWorld& world, BodyId body) {
    BodyState state;
    check(world.read_pose(body, state), "expected a live body");
    return state;
}

BodyId box(PhysicsWorld& world, BodyType type, Vec2 position, Vec2 size,
           Vec2 velocity = {}, float bounce = 0, bool bullet = false) {
    BodyDef def;
    def.type = type;
    def.pose.position = position;
    def.velocity = velocity;
    def.bullet = bullet;
    const BodyId body = world.create_body(def);
    ColliderDef collider;
    collider.shape = Shape::box(size);
    collider.material.restitution = bounce;
    world.create_collider(body, collider);
    return body;
}

void geometry() {
    const Shape square = Shape::box({1, 1});
    const Shape circle = Shape::circle(0.25f);
    const auto face = contact(square, {}, square, {{1.5f, 0}, 0});
    check(face.point_count == 2 && near(face.normal.x, 1) && near(face.separation, -0.5f),
          "boxes must clip to a two-point face");
    const auto rounded = contact(circle, {{1.1f, 1.1f}, 0}, square, {});
    check(rounded.separation < -0.10f && rounded.normal.x < -0.7f && rounded.normal.y < -0.7f,
          "circle against a polygon corner must use the vertex normal");
    const auto rotated = sweep(Shape::box({2, 0.08f}), {}, {}, 1.5707963f,
                               Shape::circle(0.1f), {{1.15f, 1.15f}, 0});
    check(rotated.hit && !rotated.iteration_limit && rotated.fraction > 0.3f && rotated.fraction < 0.6f,
          "angular sweep must detect intermediate contact");
    const Aabb wall{{1, -10}, {1.05f, 10}};
    const auto moved = move_and_slide({}, {3, 1}, [&](Vec2 point, Vec2 remaining) {
        return sweep_aabb(point, {0.1f, 0.1f}, remaining, wall);
    });
    check(moved.blocked && near(moved.position.x, 0.9f) && near(moved.position.y, 1),
          "character sweep must stay outside the wall and preserve the slide");
    check(sweep_aabb({1.02f, 0}, {0.1f, 0.1f}, {1, 0}, wall).initial_overlap,
          "embedded casts must be distinguishable");
}

void clock_checks() {
    for (const int fps : {30, 60, 144}) {
        FixedClock clock;
        int ticks = 0;
        for (int i = 0; i < fps; ++i) {
            ticks += clock.advance(1.0 / fps);
        }
        check(ticks == 60 && clock.alpha() < 1e-7, "fixed clock must agree across frame rates");
    }
    FixedClock clock;
    check(clock.advance(0.005) == 0 && clock.advance(10, true) == 0,
          "paused time must not consume the remainder");
    check(clock.advance(1) == 4 && clock.overload_frames() == 1
          && clock.dropped_seconds() > 0.9 && clock.alpha() > 0.29 && clock.alpha() < 0.31,
          "overload must discard whole ticks while preserving the remainder");
}

void momentum_and_ccd() {
    PhysicsWorld world;
    const BodyId wall = box(world, BodyType::Static, {0.55f, 0}, {0.025f, 2});
    const BodyId bullet = box(world, BodyType::Dynamic, {}, {0.05f, 0.05f}, {60, 0}, 0.6f);
    world.step();
    const BodyState bounced = read(world, bullet);
    check(bounced.pose.position.x < 0.5f && near(bounced.velocity.x, -36, 0.72f),
          "a fast box must rebound off a thin wall with the configured restitution");
    const auto events = world.drain_events();
    int impacts = 0;
    for (const auto& event : events) {
        impacts += event.type == EventType::Impact;
    }
    check(impacts == 1, "one impact per pair per tick");

    const auto before = world.ray_cast({0.4f, 2}, {0.3f, 0});
    world.shift_origin({32, -32});
    const auto after = world.ray_cast({-31.6f, 34}, {0.3f, 0});
    check(before.size() == after.size() && !after.empty()
          && before.front().body == wall && near(before.front().fraction, after.front().fraction),
          "origin shifts must preserve query hits and identity");

    PhysicsWorld both;
    const auto a = box(both, BodyType::Dynamic, {-0.5f, 0}, {0.1f, 0.1f}, {60, 0}, 0.5f, true);
    const auto b = box(both, BodyType::Dynamic, {0.5f, 0}, {0.1f, 0.1f}, {-60, 0}, 0.5f);
    both.step();
    const auto first = read(both, a);
    const auto second = read(both, b);
    check(first.pose.position.x < second.pose.position.x && near(first.velocity.x, -30, 0.6f)
          && near(first.velocity.x + second.velocity.x, 0, 0.01f),
          "relative CCD must preserve momentum when two dynamic bodies meet at speed");
}

void sensor_and_handles() {
    PhysicsWorld world;
    const auto fixture = world.create_body({});
    ColliderDef gate;
    gate.shape = Shape::box({0.025f, 1});
    gate.sensor = gate.swept_sensor = true;
    const auto collider = world.create_collider(fixture, gate);
    const auto mover = box(world, BodyType::Dynamic, {-1, 0}, {0.05f, 0.05f}, {160, 0});
    world.step();
    const auto events = world.drain_events();
    check(events.size() == 2 && events[0].type == EventType::TriggerEnter
          && events[1].type == EventType::TriggerExit && events[0].fraction < events[1].fraction,
          "a transient sensor pass must emit ordered enter and exit events");
    check(near(read(world, mover).velocity.x, 160), "sensors must not apply impulses");
    world.teleport(mover, {});
    world.set_velocity(mover, {});
    world.step();
    world.drain_events();
    check(world.remove_collider(collider, EndReason::Unloaded), "sensor removal");
    const auto exits = world.drain_events();
    const auto replacement = world.create_collider(fixture, gate);
    check(exits.size() == 1 && exits[0].reason == EndReason::Unloaded
          && exits[0].type == EventType::TriggerExit && replacement != collider
          && !world.remove_collider(collider), "unload reason and stale generation");
    check(world.ray_cast({-1, 0}, {2, 0}, {{}, mover, false}).empty()
          && world.ray_cast({-1, 0}, {2, 0}, {{}, mover, true}).size() == 1,
          "queries must filter sensors and ignored bodies");
}

void support_and_joints() {
    PhysicsWorld world({0, -9.81f});
    const auto floor = box(world, BodyType::Static, {0, -0.25f}, {4, 0.25f});
    std::vector<BodyId> stack;
    for (int i = 0; i < 10; ++i) {
        stack.push_back(box(world, BodyType::Dynamic, {0, 0.25f + i * 0.5f}, {0.25f, 0.25f}));
    }
    for (int i = 0; i < 600; ++i) {
        world.step();
        world.drain_events();
    }
    for (std::size_t i = 0; i < stack.size(); ++i) {
        const auto state = read(world, stack[i]);
        const float shift = 0.25f + static_cast<float>(i) * 0.5f - state.pose.position.y;
        if (!state.sleeping || shift >= 0.02f * (i + 1) || !near(state.pose.position.x, 0, 0.08f)) {
            std::cerr << "stack[" << i << "]: x=" << state.pose.position.x << " y="
                      << state.pose.position.y << " angle=" << state.pose.angle << " v="
                      << state.velocity.x << ',' << state.velocity.y << " sleep=" << state.sleeping << '\n';
        }
        check(state.sleeping && shift < 0.02f * (i + 1) && near(state.pose.position.x, 0, 0.08f),
              "ten-box stack must settle within the penetration tolerance");
    }
    world.remove_body(floor);
    world.step();
    check(!read(world, stack.back()).sleeping, "removing a support wakes the connected stack");

    PhysicsWorld pendulum({0, -9.81f});
    const auto fixed = pendulum.create_body({});
    const auto weight = box(pendulum, BodyType::Dynamic, {0, -2}, {0.1f, 0.1f});
    JointDef link;
    link.a = fixed;
    link.b = weight;
    link.length = 2;
    const auto handle = pendulum.create_joint(link);
    for (int i = 0; i < 100; ++i) {
        pendulum.step();
    }
    check(near(read(pendulum, weight).pose.position.y, -2, 0.005f), "distance constraint drift");
    pendulum.remove_joint(handle);
    pendulum.step();
    check(read(pendulum, weight).velocity.y < 0, "removing a joint must release its supported body");
    const auto removed = pendulum.drain_events();
    check(removed.size() == 1 && removed[0].type == EventType::JointRemoved && removed[0].joint == handle,
          "joint removal must report the original handle once");

    PhysicsWorld hinge;
    const auto base = hinge.create_body({});
    const auto paddle = box(hinge, BodyType::Dynamic, {}, {0.6f, 0.15f});
    JointDef revolute;
    revolute.type = JointType::Revolute;
    revolute.a = base;
    revolute.b = paddle;
    revolute.limit = true;
    revolute.lower_angle = -0.3f;
    revolute.upper_angle = 0.3f;
    revolute.motor_speed = 9;
    revolute.max_motor_torque = 0.04f;
    hinge.create_joint(revolute);
    hinge.step();
    const auto first = read(hinge, paddle);
    check(near(first.angular_velocity * first.inertia / static_cast<float>(FixedClock::tick_seconds),
               revolute.max_motor_torque, 0.0001f), "hinge motor must respect its torque limit");
    for (int i = 0; i < 240; ++i) {
        hinge.step();
    }
    check(near(read(hinge, paddle).pose.angle, 0.3f, 0.001f), "hinge must stop at the upper limit");

    PhysicsWorld sliding;
    const auto crate = box(sliding, BodyType::Dynamic, {}, {0.5f, 0.5f}, {3, 0});
    sliding.set_ground_friction(crate, 0.45f, 0.4f);
    for (int i = 0; i < 120; ++i) {
        sliding.step();
    }
    check(near(read(sliding, crate).pose.position.x, 9 / (2 * 0.4f * 9.81f), 0.045f),
          "ground friction must agree with the analytic stopping distance");
}

void broad_phase_tree() {
    PhysicsWorld world;
    std::vector<BodyId> fixtures;
    for (int i = 0; i < 256; ++i) {
        fixtures.push_back(box(world, BodyType::Static, {2.0f * i, 0}, {0.25f, 0.25f}));
    }
    for (std::size_t i = 0; i < fixtures.size(); ++i) {
        if (i % 2 == 0) {
            world.remove_body(fixtures[i]);
        } else {
            world.teleport(fixtures[i], {{2.0f * i, 1.0f}, 0});
        }
    }
    const auto hits = world.ray_cast({-1, 1}, {514, 0});
    check(hits.size() == 128, "tree must remain queryable after mixed deletions and moves");
    for (std::size_t i = 0; i < hits.size(); ++i) {
        check(hits[i].body == fixtures[i * 2 + 1], "broad-phase result order must be stable along the cast");
    }
}

void physical_objects() {
    using uniscope::d2::Object;
    PhysicsWorld world;
    PhysicalObject preset;
    BodyDef def;
    def.type = BodyType::Dynamic;
    def.mass_override = 4;
    preset.setBodyDefinition(def);
    ColliderDef fixture;
    fixture.shape = Shape::box({0.4f, 0.3f});
    fixture.material = {2, 0.4f, 0.2f};
    preset.addCollider(fixture);

    Object object;
    object.setPosition(7, 1);
    const auto first = preset.instantiate(world);
    const auto second = preset.instantiate(world, object);
    check(first.body != second.body && first.colliders.front() != second.colliders.front(),
          "physical preset must create independent instances");
    check(near(read(world, second.body).pose.position.x, 7) && near(read(world, second.body).mass, 4),
          "instance must use the target object's placement and the preset mass");
    const auto hits = world.ray_cast({6, 1}, {2, 0});
    check(hits.size() == 1 && hits.front().entity == object.id(),
          "queries must identify the object the preset was applied to");
    world.apply_impulse(first.body, {4, 0}, {});
    check(near(read(world, first.body).velocity.x, 1) && near(read(world, second.body).velocity.x, 0),
          "impulses must remain local to the chosen instance");
    world.step();
    Object presentation;
    check(first.syncTransform(world, presentation, 0.5f)
          && near(presentation.transform().x, static_cast<float>(FixedClock::tick_seconds) * 0.5f),
          "physical instance must sync the interpolated scene transform");

    ColliderDef invalid = fixture;
    invalid.material.density = -1;
    preset.addCollider(invalid);
    object.setPosition(12, 1);
    bool rejected = false;
    try {
        preset.instantiate(world, object);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    check(rejected && world.ray_cast({11, 1}, {2, 0}).empty(),
          "invalid collider must roll back the partially instantiated body");
}

} // namespace

int main() {
    geometry();
    clock_checks();
    momentum_and_ccd();
    sensor_and_handles();
    support_and_joints();
    broad_phase_tree();
    physical_objects();
}
