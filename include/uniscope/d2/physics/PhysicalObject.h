/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#pragma once

#include "uniscope/d2/Object.h"
#include "uniscope/d2/physics/PhysicsWorld.h"

namespace uniscope::d2::physics {

struct PhysicalInstance {
    BodyId body{};
    std::vector<ColliderId> colliders;

    // Copy the committed physics pose into the scene object. Alpha is the
    // fixed-clock interpolation fraction for presentation on this frame.
    bool syncTransform(const PhysicsWorld& world, Object& object, float alpha = 1) const;
};

// Reusable physical preset. Each instantiation creates independent state in
// the supplied world. The caller can remove an instance through remove_body.
class PhysicalObject : public Object {
public:
    void setBodyDefinition(BodyDef body);
    BodyDef bodyDefinition() const;
    void addCollider(ColliderDef collider);
    const std::vector<ColliderDef>& colliderDefinitions() const { return colliders_; }

    PhysicalInstance instantiate(PhysicsWorld& world) const;
    // Apply the same preset at another object's transform; the object's
    // numeric scene id supplies the default entity key for physics events.
    PhysicalInstance instantiate(PhysicsWorld& world, const Object& object) const;

private:
    BodyDef body_{};
    std::vector<ColliderDef> colliders_;
};

} // namespace uniscope::d2::physics
