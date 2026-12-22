/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#pragma once

#include "uniscope/d2/SceneObject2D.h"

#include <string>
#include <string_view>
#include <utility>

namespace uniscope::d2 {

class Object : public SceneObject2D {
public:
    using SceneObject2D::SceneObject2D;

    const std::string& objectKey() const { return object_key_; }
    void setObjectKey(std::string key) { object_key_ = std::move(key); }
    const std::string& typeId() const { return type_id_; }
    void setTypeId(std::string type) { type_id_ = std::move(type); }

private:
    std::string object_key_;
    std::string type_id_;
};

// Optional roles can be combined on an Object, including a PhysicalObject.
class InteractiveObject {
public:
    virtual ~InteractiveObject() = default;
    virtual bool interact(Object& actor, std::string_view action) = 0;
};

class ActiveObject {
public:
    virtual ~ActiveObject() = default;
    virtual void tick(float seconds) = 0;
};

class SpecialObject {
public:
    virtual ~SpecialObject() = default;
    virtual bool executeSpecialAction(Object& actor, std::string_view action) = 0;
};

} // namespace uniscope::d2
