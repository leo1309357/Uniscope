/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#include "uniscope/d2/physics/PhysicalObject.h"

#include <algorithm>
#include <cmath>

namespace uniscope::d2::physics {

bool PhysicalInstance::syncTransform(const PhysicsWorld& world, Object& object, float alpha) const {
    BodyState state;
    if (!std::isfinite(alpha) || !world.read_pose(body, state)) {
        return false;
    }
    alpha = std::clamp(alpha, 0.0f, 1.0f);
    const Vec2 position = state.previous.position + (state.pose.position - state.previous.position) * alpha;
    Transform2D transform = object.transform();
    transform.x = position.x;
    transform.y = position.y;
    transform.rotation = state.previous.angle + (state.pose.angle - state.previous.angle) * alpha;
    object.setTransform(transform);
    return true;
}

void PhysicalObject::setBodyDefinition(BodyDef body) {
    body_ = body;
    Transform2D placement = transform();
    placement.x = body.pose.position.x;
    placement.y = body.pose.position.y;
    placement.rotation = body.pose.angle;
    setTransform(placement);
}

BodyDef PhysicalObject::bodyDefinition() const {
    BodyDef result = body_;
    const auto& placement = transform();
    result.pose = {{placement.x, placement.y}, placement.rotation};
    return result;
}

void PhysicalObject::addCollider(ColliderDef collider) {
    colliders_.push_back(std::move(collider));
}

PhysicalInstance PhysicalObject::instantiate(PhysicsWorld& world) const {
    return instantiate(world, *this);
}

PhysicalInstance PhysicalObject::instantiate(PhysicsWorld& world, const Object& object) const {
    BodyDef body = body_;
    const auto& placement = object.transform();
    body.pose = {{placement.x, placement.y}, placement.rotation};
    if (&object != this || body.entity == 0) {
        body.entity = object.id();
    }

    PhysicalInstance instance;
    instance.colliders.reserve(colliders_.size());
    instance.body = world.create_body(body);
    try {
        for (const auto& collider : colliders_) {
            instance.colliders.push_back(world.create_collider(instance.body, collider));
        }
    } catch (...) {
        world.remove_body(instance.body);
        throw;
    }
    return instance;
}

} // namespace uniscope::d2::physics
