// LOVE3D — 3D physics: collision shapes, BVH, rigid bodies, world.
// Zlib license.
//
// A lightweight, dependency-free 3D physics system. Box2D (via LÖVE) remains the
// 2D physics backend; this module provides collision detection and rigid-body
// integration for the 3D world. A full constraint/joint solver is a follow-up.
#pragma once

#include "love3d/L3DTypes.h"

#include <cstdint>
#include <vector>

namespace love3d
{

enum class ShapeType
{
    BOX,
    SPHERE,
    CAPSULE,
};

struct CollisionShape
{
    ShapeType type = ShapeType::BOX;
    Vec3 boxHalf{0.5f, 0.5f, 0.5f};   // for BOX
    float radius = 0.5f;             // for SPHERE / CAPSULE
    float height = 1.0f;             // for CAPSULE (total height)
};

// Compute the world-space AABB of a shape at a position.
AABB shapeBounds(const CollisionShape &shape, const Vec3 &position);

struct RigidBody
{
    Vec3 position{0, 0, 0};
    Vec3 velocity{0, 0, 0};
    Vec3 angularVelocity{0, 0, 0};
    Vec3 force{0, 0, 0};
    Vec3 torque{0, 0, 0};

    float mass = 1.0f;
    float invMass = 1.0f;
    bool isStatic = false;

    CollisionShape shape;
    AABB bounds; // cached, updated by World::step

    void applyForce(const Vec3 &f) { force += f; }
    void applyImpulse(const Vec3 &j) { velocity += j * invMass; }
    void setMass(float m);
};

// Axis-aligned bounding-volume hierarchy for broad-phase collision/culling.
class BVH
{
public:
    struct Node
    {
        AABB bounds;
        int left = -1;
        int right = -1;
        int item = -1; // leaf: index into the source array, -1 if internal
    };
    std::vector<Node> nodes;

    void build(const std::vector<AABB> &items);
    // Query all items whose AABB intersects `region`. Returns item indices.
    void query(const AABB &region, std::vector<int> &out) const;
    size_t leafCount() const;
};

class World
{
public:
    std::vector<RigidBody *> bodies;

    void addBody(RigidBody *b);
    void removeBody(RigidBody *b);
    void clear();

    // Integrate all dynamic bodies and run collision detection.
    // Gravity is applied to dynamic bodies by default.
    void step(float dt, const Vec3 &gravity = Vec3(0, -9.81f, 0));

    // Broad-phase query: bodies whose AABB intersects `region`.
    std::vector<RigidBody *> queryAABB(const AABB &region) const;

    // Narrow-phase: does body `a` collide with body `b`? (AABB test + shape test)
    static bool collides(const RigidBody &a, const RigidBody &b);

    // Simple impulse-based resolution between two dynamic bodies (positional
    // correction + elastic response). Returns true if a collision was resolved.
    static bool resolveCollision(RigidBody &a, RigidBody &b);

private:
    BVH broadPhase;
    bool broadDirty = true;
    void rebuildBroadPhase();
};

} // namespace love3d
