/*
 * Copyright (c) 2026 Leo Jeang. All Rights Reserved.
 */
#include "PhysicsMath.h"
#include "AabbTree.h"

#include <limits>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace uniscope::d2::physics {
namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kContactMargin = 0.00015f;
constexpr float kPositionSlop = 0.005f;
constexpr float kMaxCorrection = 0.05f;
constexpr float kRestitutionThreshold = 1.0f;
constexpr float kSubstep = FixedClock::substep_seconds;

template<class Id, class Value>
class Slots {
    struct Slot {
        std::uint32_t generation = 1;
        std::optional<Value> value;
    };
public:
    Id add(Value value) {
        std::uint32_t index;
        if (free_.empty()) {
            index = static_cast<std::uint32_t>(slots_.size());
            slots_.emplace_back();
        } else {
            index = free_.back();
            free_.pop_back();
        }
        Slot& slot = slots_[index];
        slot.value.emplace(std::move(value));
        return {index, slot.generation};
    }

    const Value* get(Id id) const {
        if (!id || id.slot >= slots_.size()) {
            return nullptr;
        }
        const Slot& slot = slots_[id.slot];
        return slot.generation == id.generation && slot.value ? &*slot.value : nullptr;
    }

    Value* get(Id id) { return const_cast<Value*>(std::as_const(*this).get(id)); }

    bool remove(Id id) {
        if (!get(id)) {
            return false;
        }
        Slot& slot = slots_[id.slot];
        slot.value.reset();
        if (++slot.generation != 0) {
            free_.push_back(id.slot);
        }
        return true;
    }

    template<class Callback>
    void each(const Callback& callback) const {
        for (std::uint32_t i = 0; i < slots_.size(); ++i) {
            const Slot& slot = slots_[i];
            if (slot.value) {
                callback(Id{i, slot.generation}, *slot.value);
            }
        }
    }

    template<class Callback>
    void each(const Callback& callback) {
        std::as_const(*this).each([&](Id id, const Value& value) {
            callback(id, const_cast<Value&>(value));
        });
    }

private:
    std::vector<Slot> slots_;
    std::vector<std::uint32_t> free_;
};

struct MassData {
    Vec2 centre{};
    float area = 0;
    float inertia = 0; // Per unit density, about the shape centroid.
};

MassData mass_data(const Shape& shape) {
    const float radius = shape.radius();
    if (shape.vertex_count() == 1) {
        const float area = kPi * radius * radius;
        return {shape.vertex(0), area, 0.5f * area * radius * radius};
    }
    if (shape.vertex_count() == 2) {
        const Vec2 a = shape.vertex(0);
        const Vec2 b = shape.vertex(1);
        const float length = detail::length(b - a);
        const float rectangle = 2 * radius * length;
        const float caps = kPi * radius * radius;
        const float rectangle_inertia = rectangle * (length * length + 4 * radius * radius) / 12;
        const float cap_inertia = caps * (radius * radius * 0.5f + length * length * 0.25f)
            + (4.0f / 3) * length * radius * radius * radius;
        return {(a + b) * 0.5f, rectangle + caps, rectangle_inertia + cap_inertia};
    }
    // Shift the integral near the polygon before subtracting the centroid term.
    const Vec2 origin = shape.vertex(0);
    float area = 0;
    float inertia = 0;
    Vec2 centre{};
    for (std::size_t i = 1; i + 1 < shape.vertex_count(); ++i) {
        const Vec2 a = shape.vertex(i) - origin;
        const Vec2 b = shape.vertex(i + 1) - origin;
        const float triangle = cross(a, b) * 0.5f;
        area += triangle;
        centre = centre + (a + b) * (triangle / 3);
        inertia += triangle * (dot(a, a) + dot(a, b) + dot(b, b)) / 6;
    }
    centre = centre * (1 / area);
    return {origin + centre, area, std::max(0.0f, inertia - area * dot(centre, centre))};
}

struct Body {
    BodyDef def;
    Pose previous{};
    Pose centre{};
    Vec2 local_centre{};
    Vec2 velocity{};
    float angular_velocity = 0;
    float mass = 0;
    float inertia = 0;
    float inv_mass = 0;
    float inv_inertia = 0;
    Vec2 force{};
    float torque = 0;
    float still_seconds = 0;
    bool sleeping = false;
    float static_friction = 0;
    float sliding_friction = 0;
    float support_acceleration = 0;
    std::optional<Pose> target;
    std::vector<ColliderId> colliders;

    Pose anchor() const {
        return {centre.position - detail::rotate(local_centre, centre.angle), centre.angle};
    }

    void wake() {
        sleeping = false;
        still_seconds = 0;
    }
};

struct Collider {
    BodyId body;
    ColliderDef def;
    Shape centred_shape;
    int proxy = -1;
    Aabb tight{};
};

struct Joint {
    JointDef def;
    float reference_angle = 0;
    float motor_impulse = 0;
};

using PairKey = std::pair<std::uint32_t, std::uint32_t>;

struct Pair {
    ColliderId a;
    ColliderId b;
    PairKey key() const { return {a.slot, b.slot}; }
};

struct PointConstraint {
    Vec2 point{};
    Vec2 local_a{};
    Vec2 local_b{};
    float normal_impulse = 0;
    float tangent_impulse = 0;
    float initial_impulse = 0;
    float target_velocity = 0;
    float approach_speed = 0;
};

struct Contact {
    Pair pair;
    Vec2 normal{};
    std::array<PointConstraint, 2> points{};
    int count = 0;
    bool sensor = false;
    bool fresh = false;
};

Vec2 point_velocity(const Body& body, Vec2 offset) {
    return body.velocity + perpendicular(offset) * body.angular_velocity;
}

float effective_mass(const Body& a, const Body& b, Vec2 r_a, Vec2 r_b, Vec2 axis) {
    const float arm_a = cross(r_a, axis);
    const float arm_b = cross(r_b, axis);
    return a.inv_mass + b.inv_mass + a.inv_inertia * arm_a * arm_a
        + b.inv_inertia * arm_b * arm_b;
}

void impulse(Body& a, Body& b, Vec2 j, Vec2 r_a, Vec2 r_b) {
    a.velocity = a.velocity - j * a.inv_mass;
    b.velocity = b.velocity + j * b.inv_mass;
    a.angular_velocity -= a.inv_inertia * cross(r_a, j);
    b.angular_velocity += b.inv_inertia * cross(r_b, j);
}

void correct_pose(Body& a, Body& b, Vec2 j, Vec2 r_a, Vec2 r_b) {
    a.centre.position = a.centre.position - j * a.inv_mass;
    b.centre.position = b.centre.position + j * b.inv_mass;
    a.centre.angle -= a.inv_inertia * cross(r_a, j);
    b.centre.angle += b.inv_inertia * cross(r_b, j);
}

bool solve_normal_pair(Contact& contact, Body& a, Body& b) {
    const Vec2 n = contact.normal;
    auto& p = contact.points[0];
    auto& q = contact.points[1];
    const Vec2 pa = p.point - a.centre.position;
    const Vec2 pb = p.point - b.centre.position;
    const Vec2 qa = q.point - a.centre.position;
    const Vec2 qb = q.point - b.centre.position;
    const float k11 = effective_mass(a, b, pa, pb, n);
    const float k22 = effective_mass(a, b, qa, qb, n);
    const float k12 = a.inv_mass + b.inv_mass
        + a.inv_inertia * cross(pa, n) * cross(qa, n)
        + b.inv_inertia * cross(pb, n) * cross(qb, n);
    const float determinant = k11 * k22 - k12 * k12;
    if (determinant <= 0.001f * k11 * k22) {
        return false;
    }
    const float b1 = dot(point_velocity(b, pb) - point_velocity(a, pa), n) - p.target_velocity
        - k11 * p.normal_impulse - k12 * q.normal_impulse;
    const float b2 = dot(point_velocity(b, qb) - point_velocity(a, qa), n) - q.target_velocity
        - k12 * p.normal_impulse - k22 * q.normal_impulse;
    float x = (k12 * b2 - k22 * b1) / determinant;
    float y = (k12 * b1 - k11 * b2) / determinant;
    if (x < 0 || y < 0) {
        x = -b1 / k11;
        y = 0;
        if (x < 0 || k12 * x + b2 < 0) {
            x = 0;
            y = -b2 / k22;
            if (y < 0 || k12 * y + b1 < 0) {
                if (b1 < 0 || b2 < 0) {
                    return false;
                }
                y = 0;
            }
        }
    }
    impulse(a, b, n * (x - p.normal_impulse), pa, pb);
    impulse(a, b, n * (y - q.normal_impulse), qa, qb);
    p.normal_impulse = x;
    q.normal_impulse = y;
    return true;
}

bool nonnegative(float value) { return std::isfinite(value) && value >= 0; }

void validate_collider(const Body& owner, const ColliderDef& def) {
    if (!detail::finite(def.local_pose) || !nonnegative(def.material.density)
        || !nonnegative(def.material.friction) || !nonnegative(def.material.restitution)
        || def.material.restitution > 1 || def.shape.vertex_count() == 0
        || (def.shape.vertex_count() == 1 && def.shape.radius() == 0)) {
        throw std::invalid_argument("invalid collider definition");
    }
    if (owner.def.type == BodyType::Dynamic && !def.sensor) {
        const MassData data = mass_data(def.shape);
        if (data.area <= 0 || def.material.density <= 0 || !std::isfinite(data.area * def.material.density)
            || !std::isfinite(data.inertia * def.material.density)) {
            throw std::invalid_argument("dynamic colliders require finite positive area and density");
        }
    }
}

} // namespace

struct PhysicsWorld::Impl {
    explicit Impl(Vec2 acceleration) : gravity(acceleration) {}

    Vec2 gravity;
    Slots<BodyId, Body> bodies;
    Slots<ColliderId, Collider> colliders;
    Slots<JointId, Joint> joints;
    std::map<PairKey, Contact> contacts;
    std::map<PairKey, std::size_t> impacts;
    std::vector<Event> events;
    std::uint64_t tick = 0;
    StepStats statistics{};
    detail::AabbTree tree;

    Body& body(ColliderId id) { return *bodies.get(colliders.get(id)->body); }
    const Body& body(ColliderId id) const { return *bodies.get(colliders.get(id)->body); }

    void update_proxy(ColliderId id, Collider& collider, const Body& owner, float duration) {
        const Aabb start = bounds(collider.centred_shape, owner.centre);
        const Vec2 delta = owner.velocity * duration;
        const float turn = std::abs(owner.angular_velocity * duration);
        collider.tight = detail::expand(
            {start.min + detail::min(delta, {}), start.max + detail::max(delta, {})},
            kContactMargin + turn * detail::radius_about(collider.centred_shape));
        if (collider.proxy < 0) {
            collider.proxy = tree.insert(id, collider.tight);
        } else {
            tree.update(collider.proxy, collider.tight);
        }
    }

    void update_mass(Body& body) {
        const Pose anchor = body.anchor();
        Vec2 centre{};
        float mass = 0;
        float inertia = 0;
        if (body.def.type == BodyType::Dynamic) {
            for (ColliderId id : body.colliders) {
                const Collider& collider = *colliders.get(id);
                if (collider.def.sensor) {
                    continue;
                }
                const MassData data = mass_data(collider.def.shape);
                const float density = collider.def.material.density;
                const float piece_mass = density * data.area;
                const Vec2 piece_centre = detail::transform(collider.def.local_pose, {data.centre, 0}).position;
                mass += piece_mass;
                centre = centre + piece_centre * piece_mass;
                inertia += data.inertia * density + piece_mass * dot(piece_centre, piece_centre);
            }
            if (mass > 0) {
                centre = centre * (1 / mass);
                inertia = std::max(0.0f, inertia - mass * dot(centre, centre));
                if (body.def.mass_override > 0) {
                    inertia *= body.def.mass_override / mass;
                    mass = body.def.mass_override;
                }
            } else {
                mass = body.def.mass_override > 0 ? body.def.mass_override : 1;
            }
        }
        const Vec2 old_centre = body.centre.position;
        body.local_centre = centre;
        body.centre.position = anchor.position + detail::rotate(centre, anchor.angle);
        body.velocity = body.velocity
            + perpendicular(body.centre.position - old_centre) * body.angular_velocity;
        body.mass = mass;
        body.inertia = inertia;
        body.inv_mass = mass > 0 ? 1 / mass : 0;
        body.inv_inertia = inertia > 0 && !body.def.fixed_rotation ? 1 / inertia : 0;
        for (ColliderId id : body.colliders) {
            Collider& collider = *colliders.get(id);
            Pose local = collider.def.local_pose;
            local.position = local.position - centre;
            collider.centred_shape = collider.def.shape.transformed(local);
            update_proxy(id, collider, body, 0);
        }
        body.wake();
    }

    auto shape_key(ColliderId id) const {
        const Collider& collider = *colliders.get(id);
        return std::tuple{body(id).def.entity, collider.def.shape_slot, id.slot};
    }

    bool pair_less(Pair a, Pair b) const {
        return std::tuple{shape_key(a.a), shape_key(a.b)}
            < std::tuple{shape_key(b.a), shape_key(b.b)};
    }

    std::vector<Pair> pairs(float duration) {
        colliders.each([&](ColliderId id, Collider& collider) {
            const Body& owner = *bodies.get(collider.body);
            if (owner.def.type != BodyType::Static) {
                update_proxy(id, collider, owner, duration);
            }
        });
        std::vector<Pair> result;
        const auto queries = [&](const Collider& c) {
            return c.def.sensor || bodies.get(c.body)->inv_mass > 0;
        };
        colliders.each([&](ColliderId a, const Collider& ca) {
            if (!queries(ca)) {
                return;
            }
            tree.query(ca.tight, [&](ColliderId b) {
                const Collider& cb = *colliders.get(b);
                if (ca.body == cb.body || !detail::matches(ca.def.filter, cb.def.filter)
                    || (b.slot < a.slot && queries(cb)) || !detail::intersects(ca.tight, cb.tight)) {
                    return;
                }
                result.push_back(shape_key(a) < shape_key(b) ? Pair{a, b} : Pair{b, a});
            });
        });
        std::sort(result.begin(), result.end(), [&](Pair a, Pair b) { return pair_less(a, b); });
        statistics.candidate_pairs += result.size();
        return result;
    }

    Manifold manifold(Pair pair) const {
        return contact(colliders.get(pair.a)->centred_shape, body(pair.a).centre,
                       colliders.get(pair.b)->centred_shape, body(pair.b).centre);
    }

    void emit(EventType type, Pair pair, float fraction, const Manifold& m = {},
              EndReason reason = EndReason::Separated) {
        events.push_back({type, reason, pair.a, pair.b, body(pair.a).def.entity,
                          body(pair.b).def.entity, tick, fraction, m.points[0], m.normal});
        events.back().material_a = colliders.get(pair.a)->def.material;
        events.back().material_b = colliders.get(pair.b)->def.material;
    }

    void invalidate(ColliderId id, EndReason reason) {
        for (auto it = contacts.begin(); it != contacts.end();) {
            const Contact& c = it->second;
            if (c.pair.a != id && c.pair.b != id) {
                ++it;
                continue;
            }
            body(c.pair.a).wake();
            body(c.pair.b).wake();
            emit(c.sensor ? EventType::TriggerExit : EventType::ContactEnd, c.pair, 1, {}, reason);
            it = contacts.erase(it);
        }
    }

    void update_contacts(const std::vector<Pair>& candidates, float time, bool warm) {
        std::map<PairKey, Contact> next;
        for (Pair pair : candidates) {
            const Manifold m = manifold(pair);
            const bool sensor = colliders.get(pair.a)->def.sensor || colliders.get(pair.b)->def.sensor;
            if (m.separation > (sensor ? 0 : kContactMargin)) {
                continue;
            }
            Body& a = body(pair.a);
            Body& b = body(pair.b);
            const auto previous = contacts.find(pair.key());
            const bool new_contact = previous == contacts.end();
            if (new_contact) {
                emit(sensor ? EventType::TriggerEnter : EventType::ContactBegin, pair, time, m);
            }
            Contact c{pair, m.normal, {}, m.point_count, sensor,
                      new_contact || previous->second.fresh};
            std::array<bool, 2> used{};
            for (int i = 0; i < m.point_count && !sensor; ++i) {
                PointConstraint& p = c.points[i];
                p.point = m.points[i];
                const Vec2 ra = p.point - a.centre.position;
                const Vec2 rb = p.point - b.centre.position;
                p.local_a = detail::rotate(ra, -a.centre.angle);
                p.local_b = detail::rotate(rb, -b.centre.angle);
                p.approach_speed = -dot(point_velocity(b, rb) - point_velocity(a, ra), m.normal);
                if (c.fresh && p.approach_speed > kRestitutionThreshold) {
                    p.target_velocity = p.approach_speed * std::max(
                        colliders.get(pair.a)->def.material.restitution,
                        colliders.get(pair.b)->def.material.restitution);
                }
                if (new_contact || !warm || dot(previous->second.normal, m.normal) < 0.95f) {
                    continue;
                }
                float best = 0.02f * 0.02f;
                int index = -1;
                for (int j = 0; j < previous->second.count; ++j) {
                    const PointConstraint& old = previous->second.points[j];
                    const Vec2 da = old.local_a - p.local_a;
                    const Vec2 db = old.local_b - p.local_b;
                    const float error = std::min(dot(da, da), dot(db, db));
                    if (!used[j] && error < best) {
                        best = error;
                        index = j;
                    }
                }
                if (index >= 0) {
                    used[index] = true;
                    const PointConstraint& old = previous->second.points[index];
                    p.normal_impulse = old.normal_impulse;
                    p.initial_impulse = old.normal_impulse;
                    p.tangent_impulse = old.tangent_impulse;
                }
            }
            next.emplace(pair.key(), c);
        }
        for (const auto& [key, c] : contacts) {
            if (next.count(key) == 0) {
                emit(c.sensor ? EventType::TriggerExit : EventType::ContactEnd, c.pair, time);
            }
        }
        contacts = std::move(next);
    }

    std::vector<Contact*> ordered_contacts() {
        std::vector<Contact*> result;
        for (auto& [key, c] : contacts) {
            if (!c.sensor) {
                result.push_back(&c);
            }
        }
        std::sort(result.begin(), result.end(), [&](const Contact* a, const Contact* b) {
            return pair_less(a->pair, b->pair);
        });
        return result;
    }

    static bool moving(const Body& b) {
        return (b.inv_mass > 0 && !b.sleeping) || (b.def.type == BodyType::Kinematic
            && (dot(b.velocity, b.velocity) > 0 || b.angular_velocity != 0));
    }

    void wake_connected(const std::vector<Contact*>& active) {
        bool changed;
        do {
            changed = false;
            const auto connect = [&](Body& a, Body& b) {
                if (a.sleeping && moving(b)) {
                    a.wake();
                    changed = true;
                }
                if (b.sleeping && moving(a)) {
                    b.wake();
                    changed = true;
                }
            };
            for (const Contact* c : active) {
                connect(body(c->pair.a), body(c->pair.b));
            }
            joints.each([&](JointId, Joint& j) {
                connect(*bodies.get(j.def.a), *bodies.get(j.def.b));
            });
        } while (changed);
    }

    void solve_joint(Joint& joint, bool position) {
        const JointDef& def = joint.def;
        Body& a = *bodies.get(def.a);
        Body& b = *bodies.get(def.b);
        if (!moving(a) && !moving(b)) {
            return;
        }
        const Vec2 ra = detail::rotate(def.anchor_a - a.local_centre, a.centre.angle);
        const Vec2 rb = detail::rotate(def.anchor_b - b.local_centre, b.centre.angle);
        const Vec2 difference = b.centre.position + rb - a.centre.position - ra;
        const auto linear = [&](Vec2 axis, float error) {
            const float mass = effective_mass(a, b, ra, rb, axis);
            if (mass <= 0) {
                return;
            }
            if (position) {
                const float correction = std::clamp(error, -kMaxCorrection, kMaxCorrection);
                correct_pose(a, b, axis * (-correction / mass), ra, rb);
            } else {
                const float velocity = dot(point_velocity(b, rb) - point_velocity(a, ra), axis);
                impulse(a, b, axis * (-velocity / mass), ra, rb);
            }
        };
        if (def.type == JointType::Distance) {
            const float distance = detail::length(difference);
            linear(distance > 1e-6f ? difference * (1 / distance) : Vec2{1, 0},
                   distance - def.length);
            return;
        }
        linear({1, 0}, difference.x);
        linear({0, 1}, difference.y);
        const float mass = a.inv_inertia + b.inv_inertia;
        if (mass <= 0) {
            return;
        }
        const float angle = b.centre.angle - a.centre.angle - joint.reference_angle;
        const float speed = b.angular_velocity - a.angular_velocity;
        if (!position && def.max_motor_torque > 0) {
            const float cap = def.max_motor_torque * kSubstep;
            const float next = std::clamp(joint.motor_impulse + (def.motor_speed - speed) / mass, -cap, cap);
            const float delta = next - joint.motor_impulse;
            joint.motor_impulse = next;
            a.angular_velocity -= a.inv_inertia * delta;
            b.angular_velocity += b.inv_inertia * delta;
        }
        if (!def.limit) {
            return;
        }
        const float error = angle - std::clamp(angle, def.lower_angle, def.upper_angle);
        if (position) {
            const float correction = std::clamp(error, -0.2f, 0.2f) / mass;
            a.centre.angle += a.inv_inertia * correction;
            b.centre.angle -= b.inv_inertia * correction;
        } else {
            const float velocity = b.angular_velocity - a.angular_velocity;
            if ((angle <= def.lower_angle && velocity < 0) || (angle >= def.upper_angle && velocity > 0)) {
                const float correction = velocity / mass;
                a.angular_velocity += a.inv_inertia * correction;
                b.angular_velocity -= b.inv_inertia * correction;
            }
        }
    }

    void solve_velocity(float time, bool warm) {
        const auto active = ordered_contacts();
        wake_connected(active);
        if (warm) {
            for (Contact* c : active) {
                Body& a = body(c->pair.a);
                Body& b = body(c->pair.b);
                if (!moving(a) && !moving(b)) {
                    continue;
                }
                for (int i = 0; i < c->count; ++i) {
                    const PointConstraint& p = c->points[i];
                    const Vec2 j = c->normal * p.normal_impulse + perpendicular(c->normal) * p.tangent_impulse;
                    impulse(a, b, j, p.point - a.centre.position, p.point - b.centre.position);
                }
            }
        }
        for (int iteration = 0; iteration < 8; ++iteration) {
            for (Contact* c : active) {
                Body& a = body(c->pair.a);
                Body& b = body(c->pair.b);
                if (!moving(a) && !moving(b)) {
                    continue;
                }
                const Vec2 n = c->normal;
                const Vec2 t = perpendicular(n);
                const float friction = std::sqrt(colliders.get(c->pair.a)->def.material.friction)
                    * std::sqrt(colliders.get(c->pair.b)->def.material.friction);
                const bool solved_pair = c->count == 2 && solve_normal_pair(*c, a, b);
                for (int i = 0; i < c->count; ++i) {
                    PointConstraint& p = c->points[i];
                    const Vec2 ra = p.point - a.centre.position;
                    const Vec2 rb = p.point - b.centre.position;
                    if (!solved_pair) {
                        const float vn = dot(point_velocity(b, rb) - point_velocity(a, ra), n);
                        const float kn = effective_mass(a, b, ra, rb, n);
                        const float normal = std::max(0.0f, p.normal_impulse + (p.target_velocity - vn) / kn);
                        impulse(a, b, n * (normal - p.normal_impulse), ra, rb);
                        p.normal_impulse = normal;
                    }
                    const float vt = dot(point_velocity(b, rb) - point_velocity(a, ra), t);
                    const float kt = effective_mass(a, b, ra, rb, t);
                    const float cap = friction * p.normal_impulse;
                    const float tangent = std::clamp(p.tangent_impulse - vt / kt, -cap, cap);
                    impulse(a, b, t * (tangent - p.tangent_impulse), ra, rb);
                    p.tangent_impulse = tangent;
                }
            }
            joints.each([&](JointId, Joint& j) { solve_joint(j, false); });
        }
        for (Contact* c : active) {
            c->fresh = false;
            float strength = 0;
            float speed = 0;
            for (int i = 0; i < c->count; ++i) {
                const PointConstraint& p = c->points[i];
                speed = std::max(speed, p.approach_speed);
                strength += std::max(0.0f, p.normal_impulse - p.initial_impulse);
            }
            if (speed <= 0.25f || strength <= 0) {
                continue;
            }
            const auto [it, inserted] = impacts.emplace(c->pair.key(), events.size());
            if (inserted) {
                Manifold m;
                m.normal = c->normal;
                m.points[0] = c->points[0].point;
                emit(EventType::Impact, c->pair, time, m);
            }
            Event& event = events[it->second];
            event.approach_speed = std::max(event.approach_speed, speed);
            event.normal_impulse += strength;
        }
    }

    void solve_position(const std::vector<Pair>& candidates) {
        for (int iteration = 0; iteration < 3; ++iteration) {
            for (Pair pair : candidates) {
                if (colliders.get(pair.a)->def.sensor || colliders.get(pair.b)->def.sensor) {
                    continue;
                }
                Body& a = body(pair.a);
                Body& b = body(pair.b);
                if (!moving(a) && !moving(b)) {
                    continue;
                }
                const Manifold m = manifold(pair);
                const float depth = -m.separation - kPositionSlop;
                if (depth <= 0) {
                    continue;
                }
                const float correction = std::min(kMaxCorrection, depth * 0.65f) / m.point_count;
                for (int i = 0; i < m.point_count; ++i) {
                    const Vec2 ra = m.points[i] - a.centre.position;
                    const Vec2 rb = m.points[i] - b.centre.position;
                    const float denom = effective_mass(a, b, ra, rb, m.normal);
                    correct_pose(a, b, m.normal * (correction / denom), ra, rb);
                }
            }
            joints.each([&](JointId, Joint& j) { solve_joint(j, true); });
        }
    }

    SweepHit cast_pair(Pair pair, float duration, bool reverse = false) const {
        const Body& a = body(pair.a);
        const Body& b = body(pair.b);
        const Vec2 da = a.velocity * duration;
        const Vec2 db = b.velocity * duration;
        const float wa = a.angular_velocity * duration;
        const float wb = b.angular_velocity * duration;
        const Shape& sa = colliders.get(pair.a)->centred_shape;
        const Shape& sb = colliders.get(pair.b)->centred_shape;
        if (reverse) {
            return sweep(sa, {a.centre.position + da, a.centre.angle + wa}, -da, -wa,
                         sb, {b.centre.position + db, b.centre.angle + wb}, -db, -wb);
        }
        return sweep(sa, a.centre, da, wa, sb, b.centre, db, wb);
    }

    void advance_bodies(float dt, float time, const std::vector<Pair>& candidates) {
        for (Pair pair : candidates) {
            const ColliderDef& a = colliders.get(pair.a)->def;
            const ColliderDef& b = colliders.get(pair.b)->def;
            if (!(a.sensor && a.swept_sensor) && !(b.sensor && b.swept_sensor)) {
                continue;
            }
            if (manifold(pair).separation <= 0) {
                continue;
            }
            const SweepHit entry = cast_pair(pair, dt);
            if (!entry.hit || entry.iteration_limit || entry.fraction >= 1) {
                continue;
            }
            const SweepHit exit = cast_pair(pair, dt, true);
            // A transient overlap whose endpoints are both outside would
            // otherwise go unnoticed by update_contacts().
            if (exit.hit && !exit.initial_overlap && !exit.iteration_limit
                && entry.fraction < 1 - exit.fraction) {
                Manifold m;
                m.normal = -entry.normal;
                m.points[0] = entry.point;
                emit(EventType::TriggerEnter, pair, time + entry.fraction * dt * 60, m);
                emit(EventType::TriggerExit, pair, time + (1 - exit.fraction) * dt * 60);
            }
        }
        bodies.each([&](BodyId, Body& b) {
            b.centre.position = b.centre.position + b.velocity * dt;
            b.centre.angle += b.angular_velocity * dt;
        });
    }

    std::map<std::uint32_t, BodyId> impact_island(Pair pair) const {
        std::map<std::uint32_t, BodyId> island;
        const auto add = [&](BodyId id) {
            if (bodies.get(id)->inv_mass > 0) {
                island.emplace(id.slot, id);
            }
        };
        add(colliders.get(pair.a)->body);
        add(colliders.get(pair.b)->body);
        std::size_t size;
        do {
            size = island.size();
            const auto connect = [&](BodyId a, BodyId b) {
                if (island.count(a.slot)) {
                    add(b);
                } else if (island.count(b.slot)) {
                    add(a);
                }
            };
            for (const auto& [key, contact] : contacts) {
                if (!contact.sensor) {
                    connect(colliders.get(contact.pair.a)->body, colliders.get(contact.pair.b)->body);
                }
            }
            joints.each([&](JointId, const Joint& j) { connect(j.def.a, j.def.b); });
        } while (island.size() != size);
        return island;
    }

    void substep(float base_time) {
        bodies.each([&](BodyId, Body& b) {
            if (b.inv_mass == 0 || b.sleeping) {
                return;
            }
            b.velocity = b.velocity + (gravity + b.force * b.inv_mass) * kSubstep;
            b.angular_velocity += b.torque * b.inv_inertia * kSubstep;
            b.velocity = b.velocity * (1 / (1 + kSubstep * b.def.linear_damping));
            b.angular_velocity /= 1 + kSubstep * b.def.angular_damping;
            const float speed = detail::length(b.velocity);
            const float normal_step = b.support_acceleration * kSubstep;
            if (speed <= normal_step * b.static_friction) {
                b.velocity = {};
            } else {
                b.velocity = b.velocity * std::max(0.0f, 1 - normal_step * b.sliding_friction / speed);
            }
            const float radius = std::sqrt(b.inertia * b.inv_mass);
            if (radius > 0 && !b.def.fixed_rotation) {
                const float reduction = normal_step * b.sliding_friction / radius;
                b.angular_velocity = std::copysign(
                    std::max(0.0f, std::abs(b.angular_velocity) - reduction), b.angular_velocity);
            }
        });
        joints.each([](JointId, Joint& j) { j.motor_impulse = 0; });

        auto candidates = pairs(0);
        update_contacts(candidates, base_time, true);
        solve_velocity(base_time, true);
        float remaining = kSubstep;
        std::set<PairKey> handled;
        std::map<std::uint32_t, int> impact_counts;
        struct Parked {
            Body* body;
            Vec2 velocity;
            float angular_velocity;
            float inv_mass;
            float inv_inertia;
        };
        std::vector<Parked> parked;
        const auto park = [&](Body& b) {
            parked.push_back({&b, b.velocity, b.angular_velocity, b.inv_mass, b.inv_inertia});
            b.velocity = {};
            b.angular_velocity = b.inv_mass = b.inv_inertia = 0;
        };
        // Hard bound on TOI iterations per substep: complicated stacks or
        // repeated zero-fraction hits can otherwise spin for a long time.
        constexpr int kMaxSubstepIterations = 64;
        int substepIterations = 0;
        while (remaining > 1e-7f) {
            if (++substepIterations > kMaxSubstepIterations) {
                ++statistics.toi_limit;
                const float time = base_time + (kSubstep - remaining) * 60;
                advance_bodies(remaining, time, pairs(remaining));
                remaining = 0;
                break;
            }
            candidates = pairs(remaining);
            float first = 1;
            std::optional<Pair> collision;
            bool limited = false;
            for (Pair pair : candidates) {
                const ColliderDef& ca = colliders.get(pair.a)->def;
                const ColliderDef& cb = colliders.get(pair.b)->def;
                const Body& a = body(pair.a);
                const Body& b = body(pair.b);
                if (ca.sensor || cb.sensor || (a.inv_mass > 0 && b.inv_mass > 0
                    && !a.def.bullet && !b.def.bullet)) {
                    continue;
                }
                if ((contacts.count(pair.key()) || handled.count(pair.key()))
                    && manifold(pair).separation <= kContactMargin) {
                    continue;
                }
                const SweepHit hit = cast_pair(pair, remaining);
                if (hit.hit && !hit.initial_overlap && hit.fraction < first) {
                    first = hit.fraction;
                    collision = pair;
                    limited = hit.iteration_limit;
                }
            }
            if (collision) {
                const auto island = impact_island(*collision);
                int used = 0;
                for (const auto& [slot, id] : island) {
                    used = std::max(used, impact_counts[slot]);
                }
                if (limited || (used >= 4 && !island.empty())) {
                    ++statistics.toi_limit;
                }
                // An empty island means the pair has no dynamic body (for
                // example kinematic vs static). There is nothing to park or
                // count, so let the normal advance path resolve the pair.
                if (!island.empty() && (used >= 4 || limited)) {
                    // Conservative advancement already proved this prefix
                    // safe. Stop the island there, while unrelated bodies
                    // keep the remainder of the step.
                    const float safe = remaining * first;
                    if (safe > 0) {
                        const float time = base_time + (kSubstep - remaining) * 60;
                        advance_bodies(safe, time, candidates);
                        remaining -= safe;
                    }
                    for (const auto& [slot, id] : island) {
                        park(*bodies.get(id));
                    }
                    for (ColliderId id : {collision->a, collision->b}) {
                        Body& other = body(id);
                        if (other.def.type == BodyType::Kinematic && moving(other)) {
                            park(other);
                        }
                    }
                    continue;
                }
                for (const auto& [slot, id] : island) {
                    impact_counts[slot] = used + 1;
                }
            }
            const float delta = remaining * first;
            const float time = base_time + (kSubstep - remaining) * 60;
            if (delta > 0) {
                advance_bodies(delta, time, candidates);
            }
            remaining -= delta;
            if (!collision) {
                break;
            }
            handled.insert(collision->key());
            const float collision_time = time + delta * 60;
            update_contacts(pairs(0), collision_time, false);
            solve_velocity(collision_time, false);
        }
        candidates = pairs(0);
        solve_position(candidates);
        for (const Parked& p : parked) {
            p.body->velocity = p.velocity;
            p.body->angular_velocity = p.angular_velocity;
            p.body->inv_mass = p.inv_mass;
            p.body->inv_inertia = p.inv_inertia;
        }
        update_contacts(pairs(0), base_time + 0.5f, true);
    }

    void update_sleep() {
        std::set<std::uint32_t> awake;
        bodies.each([&](BodyId id, Body& b) {
            if (b.inv_mass == 0 || b.sleeping) {
                return;
            }
            if (dot(b.velocity, b.velocity) < 0.02f * 0.02f
                && std::abs(b.angular_velocity) < 0.05f && dot(b.force, b.force) == 0 && b.torque == 0) {
                b.still_seconds += static_cast<float>(FixedClock::tick_seconds);
            } else {
                b.still_seconds = 0;
            }
            if (b.still_seconds < 0.5f) {
                awake.insert(id.slot);
            }
        });
        joints.each([&](JointId, const Joint& joint) {
            if (joint.def.max_motor_torque > 0 && joint.def.motor_speed != 0) {
                awake.insert(joint.def.a.slot);
                awake.insert(joint.def.b.slot);
            }
        });
        std::size_t previous;
        do {
            previous = awake.size();
            const auto connect = [&](BodyId a, BodyId b) {
                if (bodies.get(a)->inv_mass == 0 || bodies.get(b)->inv_mass == 0) {
                    return;
                }
                if (awake.count(a.slot) != 0 || awake.count(b.slot) != 0) {
                    awake.insert(a.slot);
                    awake.insert(b.slot);
                }
            };
            for (const auto& [key, c] : contacts) {
                if (!c.sensor) {
                    connect(colliders.get(c.pair.a)->body, colliders.get(c.pair.b)->body);
                }
            }
            joints.each([&](JointId, const Joint& j) { connect(j.def.a, j.def.b); });
        } while (awake.size() != previous);
        bodies.each([&](BodyId id, Body& b) {
            if (b.inv_mass > 0 && awake.count(id.slot) == 0) {
                b.sleeping = true;
                b.velocity = {};
                b.angular_velocity = 0;
            }
            b.force = {};
            b.torque = 0;
        });
    }

    std::vector<QueryHit> query(const Shape& shape, Pose pose, Vec2 delta,
                                QueryFilter filter, bool only_overlap) const {
        std::vector<QueryHit> results;
        if (!detail::finite(pose) || !detail::finite(delta)) {
            return results;
        }
        const Aabb start = bounds(shape, pose);
        const Aabb area = detail::expand(
            {start.min + detail::min(delta, {}), start.max + detail::max(delta, {})}, kContactMargin);
        tree.query(area, [&](ColliderId id) {
            const Collider& c = *colliders.get(id);
            const Body& owner = *bodies.get(c.body);
            if (c.body == filter.ignore || (!filter.include_sensors && c.def.sensor)
                || !detail::matches(filter.filter, c.def.filter)
                || !detail::intersects(area, bounds(c.centred_shape, owner.centre))) {
                return;
            }
            SweepHit hit;
            const Manifold m = contact(shape, pose, c.centred_shape, owner.centre);
            if (m.separation <= 0) {
                hit = {0, m.points[0], -m.normal, -m.separation, true, m.separation < 0, false};
            } else if (!only_overlap) {
                hit = sweep(shape, pose, delta, 0, c.centred_shape, owner.centre);
            }
            if (hit.hit) {
                results.push_back({hit, c.body, id, owner.def.entity, c.def.shape_slot});
            }
        });
        std::sort(results.begin(), results.end(), [](const QueryHit& a, const QueryHit& b) {
            return std::tie(a.fraction, a.entity, a.shape_slot, a.collider.slot)
                < std::tie(b.fraction, b.entity, b.shape_slot, b.collider.slot);
        });
        return results;
    }
};

PhysicsWorld::PhysicsWorld(Vec2 gravity) : impl_(std::make_unique<Impl>(gravity)) {
    if (!detail::finite(gravity)) {
        throw std::invalid_argument("gravity must be finite");
    }
}

PhysicsWorld::~PhysicsWorld() = default;
PhysicsWorld::PhysicsWorld(PhysicsWorld&&) noexcept = default;
PhysicsWorld& PhysicsWorld::operator=(PhysicsWorld&&) noexcept = default;

BodyId PhysicsWorld::create_body(const BodyDef& def) {
    if (!detail::finite(def.pose) || !detail::finite(def.velocity) || !std::isfinite(def.angular_velocity)
        || !nonnegative(def.mass_override) || !nonnegative(def.linear_damping)
        || !nonnegative(def.angular_damping)) {
        throw std::invalid_argument("invalid body definition");
    }
    Body b;
    b.def = def;
    b.centre = b.previous = def.pose;
    if (def.type != BodyType::Static) {
        b.velocity = def.velocity;
        b.angular_velocity = def.fixed_rotation ? 0 : def.angular_velocity;
    }
    impl_->update_mass(b);
    return impl_->bodies.add(std::move(b));
}

ColliderId PhysicsWorld::create_collider(BodyId id, const ColliderDef& def) {
    Body* owner = impl_->bodies.get(id);
    if (!owner) {
        throw std::invalid_argument("invalid collider body");
    }
    validate_collider(*owner, def);
    const ColliderId collider = impl_->colliders.add({id, def, def.shape});
    owner->colliders.push_back(collider);
    for (ColliderId member : owner->colliders) {
        impl_->invalidate(member, EndReason::Separated);
    }
    impl_->update_mass(*owner);
    return collider;
}

JointId PhysicsWorld::create_joint(const JointDef& def) {
    Body* a = impl_->bodies.get(def.a);
    Body* b = impl_->bodies.get(def.b);
    if (!a || !b || def.a == def.b || (a->inv_mass == 0 && b->inv_mass == 0)
        || !detail::finite(def.anchor_a) || !detail::finite(def.anchor_b) || !nonnegative(def.length)
        || !std::isfinite(def.motor_speed) || !nonnegative(def.max_motor_torque)
        || !std::isfinite(def.lower_angle) || !std::isfinite(def.upper_angle)
        || def.lower_angle > def.upper_angle) {
        throw std::invalid_argument("invalid joint definition");
    }
    a->wake();
    b->wake();
    return impl_->joints.add({def, b->centre.angle - a->centre.angle, 0});
}

bool PhysicsWorld::remove_joint(JointId id, EndReason reason) {
    const Joint* j = impl_->joints.get(id);
    if (!j) {
        return false;
    }
    Body& a = *impl_->bodies.get(j->def.a);
    Body& b = *impl_->bodies.get(j->def.b);
    a.wake();
    b.wake();
    Event event;
    event.type = EventType::JointRemoved;
    event.reason = reason;
    event.entity_a = a.def.entity;
    event.entity_b = b.def.entity;
    event.tick = impl_->tick;
    event.fraction = 1;
    event.joint = id;
    impl_->events.push_back(event);
    return impl_->joints.remove(id);
}

bool PhysicsWorld::remove_collider(ColliderId id, EndReason reason) {
    const Collider* c = impl_->colliders.get(id);
    if (!c) {
        return false;
    }
    Body& b = *impl_->bodies.get(c->body);
    impl_->invalidate(id, reason);
    impl_->tree.remove(c->proxy);
    b.colliders.erase(std::find(b.colliders.begin(), b.colliders.end(), id));
    impl_->colliders.remove(id);
    // A changed COM invalidates the local anchors used for warm starting.
    for (ColliderId member : b.colliders) {
        impl_->invalidate(member, EndReason::Separated);
    }
    impl_->update_mass(b);
    return true;
}

bool PhysicsWorld::remove_body(BodyId id, EndReason reason) {
    Body* b = impl_->bodies.get(id);
    if (!b) {
        return false;
    }
    std::vector<JointId> attached;
    impl_->joints.each([&](JointId j, const Joint& joint) {
        if (joint.def.a == id || joint.def.b == id) {
            attached.push_back(j);
        }
    });
    for (JointId joint : attached) {
        remove_joint(joint, reason);
    }
    for (ColliderId collider : b->colliders) {
        impl_->invalidate(collider, reason);
        impl_->tree.remove(impl_->colliders.get(collider)->proxy);
        impl_->colliders.remove(collider);
    }
    return impl_->bodies.remove(id);
}

bool PhysicsWorld::set_filter(ColliderId id, Filter filter) {
    Collider* c = impl_->colliders.get(id);
    if (!c) {
        return false;
    }
    if (c->def.filter.category != filter.category || c->def.filter.mask != filter.mask) {
        impl_->invalidate(id, EndReason::Separated);
        c->def.filter = filter;
    }
    return true;
}

bool PhysicsWorld::replace_collider(ColliderId id, const ColliderDef& def) {
    Collider* collider = impl_->colliders.get(id);
    if (!collider) {
        return false;
    }
    Body& body = *impl_->bodies.get(collider->body);
    validate_collider(body, def);
    for (ColliderId member : body.colliders) {
        impl_->invalidate(member, EndReason::Separated);
    }
    collider->def = def;
    impl_->update_mass(body);
    return true;
}

bool PhysicsWorld::teleport(BodyId id, Pose pose) {
    Body* b = impl_->bodies.get(id);
    if (!b || !detail::finite(pose)) {
        return false;
    }
    for (ColliderId collider : b->colliders) {
        impl_->invalidate(collider, EndReason::Separated);
    }
    b->previous = pose;
    b->centre = detail::transform(pose, {b->local_centre, 0});
    for (ColliderId collider : b->colliders) {
        impl_->update_proxy(collider, *impl_->colliders.get(collider), *b, 0);
    }
    b->target.reset();
    b->wake();
    return true;
}

bool PhysicsWorld::set_velocity(BodyId id, Vec2 velocity, float angular_velocity) {
    Body* b = impl_->bodies.get(id);
    if (!b || b->def.type == BodyType::Static || !detail::finite(velocity)
        || !std::isfinite(angular_velocity)) {
        return false;
    }
    b->velocity = velocity;
    b->angular_velocity = b->def.fixed_rotation ? 0 : angular_velocity;
    b->target.reset();
    b->wake();
    return true;
}

bool PhysicsWorld::set_kinematic_target(BodyId id, Pose target) {
    Body* b = impl_->bodies.get(id);
    if (!b || b->def.type != BodyType::Kinematic || !detail::finite(target)) {
        return false;
    }
    b->target = target;
    return true;
}

bool PhysicsWorld::set_ground_friction(BodyId id, float static_coefficient,
                                       float sliding_coefficient, float support_acceleration) {
    Body* b = impl_->bodies.get(id);
    if (!b || b->inv_mass == 0 || !nonnegative(static_coefficient)
        || !nonnegative(sliding_coefficient) || !nonnegative(support_acceleration)) {
        return false;
    }
    b->static_friction = static_coefficient;
    b->sliding_friction = sliding_coefficient;
    b->support_acceleration = support_acceleration;
    return true;
}

bool PhysicsWorld::apply_force(BodyId id, Vec2 force, Vec2 world_point) {
    Body* b = impl_->bodies.get(id);
    if (!b || b->inv_mass == 0 || !detail::finite(force) || !detail::finite(world_point)) {
        return false;
    }
    b->force = b->force + force;
    b->torque += cross(world_point - b->centre.position, force);
    if (dot(force, force) > 0) {
        b->wake();
    }
    return true;
}

bool PhysicsWorld::apply_impulse(BodyId id, Vec2 value, Vec2 world_point) {
    Body* b = impl_->bodies.get(id);
    if (!b || b->inv_mass == 0 || !detail::finite(value) || !detail::finite(world_point)) {
        return false;
    }
    b->velocity = b->velocity + value * b->inv_mass;
    b->angular_velocity += b->inv_inertia * cross(world_point - b->centre.position, value);
    if (dot(value, value) > 0) {
        b->wake();
    }
    return true;
}

bool PhysicsWorld::read_pose(BodyId id, BodyState& out) const {
    const Body* b = impl_->bodies.get(id);
    if (!b) {
        return false;
    }
    out = {b->previous, b->anchor(), b->velocity, b->angular_velocity, b->mass, b->inertia, b->sleeping};
    return true;
}

void PhysicsWorld::shift_origin(Vec2 offset) {
    if (!detail::finite(offset)) {
        throw std::invalid_argument("origin offset must be finite");
    }
    impl_->bodies.each([&](BodyId, Body& b) {
        b.previous.position = b.previous.position - offset;
        b.centre.position = b.centre.position - offset;
        if (b.target) {
            b.target->position = b.target->position - offset;
        }
    });
    impl_->tree.shift(offset);
    impl_->colliders.each([&](ColliderId, Collider& c) {
        c.tight = {c.tight.min - offset, c.tight.max - offset};
    });
    for (auto& [key, c] : impl_->contacts) {
        for (PointConstraint& point : c.points) {
            point.point = point.point - offset;
        }
    }
    for (Event& e : impl_->events) {
        e.point = e.point - offset;
    }
}

void PhysicsWorld::step() {
    ++impl_->tick;
    impl_->statistics = {};
    impl_->impacts.clear();
    impl_->bodies.each([](BodyId, Body& b) {
        b.previous = b.anchor();
        if (b.target) {
            constexpr float rate = static_cast<float>(1 / FixedClock::tick_seconds);
            b.velocity = (b.target->position - b.previous.position) * rate;
            b.angular_velocity = b.def.fixed_rotation ? 0 : (b.target->angle - b.previous.angle) * rate;
        }
    });
    impl_->substep(0);
    impl_->substep(0.5f);
    impl_->bodies.each([](BodyId, Body& b) {
        if (b.target) {
            b.target.reset();
            b.velocity = {};
            b.angular_velocity = 0;
        }
    });
    impl_->update_sleep();
}

const StepStats& PhysicsWorld::stats() const { return impl_->statistics; }

std::vector<Event> PhysicsWorld::drain_events() {
    auto events = std::exchange(impl_->events, {});
    std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) {
        return std::tie(a.tick, a.fraction, a.entity_a, a.entity_b, a.a.slot, a.b.slot)
            < std::tie(b.tick, b.fraction, b.entity_a, b.entity_b, b.a.slot, b.b.slot);
    });
    return events;
}

std::vector<QueryHit> PhysicsWorld::overlap(const Shape& shape, Pose pose, QueryFilter filter) const {
    return impl_->query(shape, pose, {}, filter, true);
}

std::vector<QueryHit> PhysicsWorld::ray_cast(Vec2 from, Vec2 delta, QueryFilter filter) const {
    return shape_cast(Shape{}, {from, 0}, delta, filter);
}

std::vector<QueryHit> PhysicsWorld::shape_cast(const Shape& shape, Pose pose, Vec2 delta,
                                               QueryFilter filter) const {
    return impl_->query(shape, pose, delta, filter, false);
}

} // namespace uniscope::d2::physics
