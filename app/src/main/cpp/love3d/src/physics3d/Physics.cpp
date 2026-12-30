// LOVE3D — 3D physics implementation.
// Zlib license.
#include "love3d/physics3d/Physics.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace love3d
{

AABB shapeBounds(const CollisionShape &shape, const Vec3 &position)
{
    switch (shape.type)
    {
        case ShapeType::BOX:
            return AABB(position - shape.boxHalf, position + shape.boxHalf);
        case ShapeType::SPHERE:
            return AABB(position - Vec3(shape.radius, shape.radius, shape.radius),
                        position + Vec3(shape.radius, shape.radius, shape.radius));
        case ShapeType::CAPSULE:
        {
            Vec3 half(shape.radius, shape.height * 0.5f, shape.radius);
            return AABB(position - half, position + half);
        }
    }
    return AABB(position, position);
}

void RigidBody::setMass(float m)
{
    mass = std::max(m, 1e-4f);
    invMass = isStatic ? 0.0f : 1.0f / mass;
}

// ---- BVH -----------------------------------------------------------------
void BVH::build(const std::vector<AABB> &items)
{
    nodes.clear();
    if (items.empty())
        return;

    std::vector<int> indices(items.size());
    for (size_t i = 0; i < items.size(); ++i) indices[i] = (int)i;

    std::function<int(std::vector<int>, int)> buildRec = [&](std::vector<int> idx, int depth) -> int
    {
        AABB bounds = items[idx[0]];
        for (int i : idx) bounds.expand(items[i]);

        int nodeIdx = (int)nodes.size();
        nodes.push_back(Node{bounds, -1, -1, -1});

        if (idx.size() <= 1 || depth > 32)
        {
            nodes[nodeIdx].item = idx.empty() ? -1 : idx[0];
            return nodeIdx;
        }

        // Split along the longest axis by median.
        Vec3 e = bounds.extents();
        int axis = 0;
        if (e.y > e.x) axis = 1;
        if (e.z > (axis == 0 ? e.x : e.y)) axis = 2;

        std::sort(idx.begin(), idx.end(), [&](int a, int b) {
            return (axis == 0 ? items[a].min.x : (axis == 1 ? items[a].min.y : items[a].min.z)) <
                   (axis == 0 ? items[b].min.x : (axis == 1 ? items[b].min.y : items[b].min.z));
        });
        size_t mid = idx.size() / 2;
        std::vector<int> left(idx.begin(), idx.begin() + mid);
        std::vector<int> right(idx.begin() + mid, idx.end());
        nodes[nodeIdx].left = buildRec(left, depth + 1);
        nodes[nodeIdx].right = buildRec(right, depth + 1);
        return nodeIdx;
    };

    buildRec(indices, 0);
}

void BVH::query(const AABB &region, std::vector<int> &out) const
{
    if (nodes.empty()) return;
    std::function<void(int)> rec = [&](int idx)
    {
        if (idx < 0 || idx >= (int)nodes.size()) return;
        const Node &n = nodes[idx];
        if (!n.bounds.intersects(region)) return;
        if (n.item >= 0)
        {
            out.push_back(n.item);
            return;
        }
        rec(n.left);
        rec(n.right);
    };
    rec(0);
}

size_t BVH::leafCount() const
{
    size_t count = 0;
    for (const Node &n : nodes)
        if (n.item >= 0) ++count;
    return count;
}

// ---- World ---------------------------------------------------------------
void World::addBody(RigidBody *b)
{
    bodies.push_back(b);
    broadDirty = true;
}

void World::removeBody(RigidBody *b)
{
    bodies.erase(std::remove(bodies.begin(), bodies.end(), b), bodies.end());
    broadDirty = true;
}

void World::clear()
{
    bodies.clear();
    broadDirty = true;
}

void World::rebuildBroadPhase()
{
    std::vector<AABB> items;
    items.reserve(bodies.size());
    for (RigidBody *b : bodies)
        items.push_back(b->bounds);
    broadPhase.build(items);
    broadDirty = false;
}

void World::step(float dt, const Vec3 &gravity)
{
    // Integrate dynamic bodies (semi-implicit Euler with linear damping).
    for (RigidBody *b : bodies)
    {
        if (b->isStatic)
        {
            b->bounds = shapeBounds(b->shape, b->position);
            continue;
        }
        b->force += gravity * b->mass;
        b->velocity += b->force * b->invMass * dt;
        b->velocity *= 0.999f; // linear damping
        b->position += b->velocity * dt;
        // Angular (no full inertia tensor integration; simple damping).
        b->angularVelocity *= 0.99f;
        b->force = Vec3(0, 0, 0);
        b->torque = Vec3(0, 0, 0);
        b->bounds = shapeBounds(b->shape, b->position);
    }

    if (broadDirty)
        rebuildBroadPhase();

    // Collision detection + resolution.
    for (size_t i = 0; i < bodies.size(); ++i)
    {
        for (size_t j = i + 1; j < bodies.size(); ++j)
        {
            RigidBody *a = bodies[i];
            RigidBody *b = bodies[j];
            if (!a->bounds.intersects(b->bounds))
                continue;
            if (collides(*a, *b))
                resolveCollision(*a, *b);
        }
    }
}

std::vector<RigidBody *> World::queryAABB(const AABB &region) const
{
    std::vector<RigidBody *> result;
    std::vector<int> idx;
    broadPhase.query(region, idx);
    for (int i : idx)
        if (i >= 0 && i < (int)bodies.size())
            result.push_back(bodies[i]);
    return result;
}

bool World::collides(const RigidBody &a, const RigidBody &b)
{
    if (!a.bounds.intersects(b.bounds))
        return false;

    // Sphere-sphere exact test.
    if (a.shape.type == ShapeType::SPHERE && b.shape.type == ShapeType::SPHERE)
        return a.position.distance(b.position) <= (a.shape.radius + b.shape.radius);

    // Sphere vs box.
    if (a.shape.type == ShapeType::SPHERE && b.shape.type == ShapeType::BOX)
    {
        Vec3 c = Vec3(clamp(a.position.x, b.bounds.min.x, b.bounds.max.x),
                      clamp(a.position.y, b.bounds.min.y, b.bounds.max.y),
                      clamp(a.position.z, b.bounds.min.z, b.bounds.max.z));
        return a.position.distance(c) <= a.shape.radius;
    }
    if (b.shape.type == ShapeType::SPHERE && a.shape.type == ShapeType::BOX)
    {
        Vec3 c = Vec3(clamp(b.position.x, a.bounds.min.x, a.bounds.max.x),
                      clamp(b.position.y, a.bounds.min.y, a.bounds.max.y),
                      clamp(b.position.z, a.bounds.min.z, a.bounds.max.z));
        return b.position.distance(c) <= b.shape.radius;
    }

    // Box-box and others: AABB overlap is the test.
    return true;
}

bool World::resolveCollision(RigidBody &a, RigidBody &b)
{
    // Positional correction based on AABB overlap (works for boxes; approximate
    // for spheres, which is acceptable for this lightweight solver).
    Vec3 overlap = Vec3(
        std::min(a.bounds.max.x, b.bounds.max.x) - std::max(a.bounds.min.x, b.bounds.min.x),
        std::min(a.bounds.max.y, b.bounds.max.y) - std::max(a.bounds.min.y, b.bounds.min.y),
        std::min(a.bounds.max.z, b.bounds.max.z) - std::max(a.bounds.min.z, b.bounds.min.z));

    // Normal = axis of minimum overlap.
    Vec3 normal = Vec3(0, 0, 0);
    float minOverlap = overlap.x;
    normal = Vec3(1, 0, 0);
    if (overlap.y < minOverlap) { minOverlap = overlap.y; normal = Vec3(0, 1, 0); }
    if (overlap.z < minOverlap) { minOverlap = overlap.z; normal = Vec3(0, 0, 1); }

    if (minOverlap <= 0.0f)
        return false;

    // Ensure normal points from a to b.
    Vec3 d = b.position - a.position;
    if (d.dot(normal) < 0.0f)
        normal = -normal;

    // Static bodies contribute zero inverse mass regardless of cached invMass.
    float invA = a.isStatic ? 0.0f : a.invMass;
    float invB = b.isStatic ? 0.0f : b.invMass;
    float totalInv = invA + invB;
    if (totalInv <= 0.0f)
        return false;

    // Positional correction (80% to leave a small slop).
    float correction = (minOverlap / totalInv) * 0.8f;
    a.position -= normal * (correction * invA);
    b.position += normal * (correction * invB);

    // Impulse response.
    Vec3 relVel = b.velocity - a.velocity;
    float velAlongNormal = relVel.dot(normal);
    if (velAlongNormal > 0.0f)
        return true; // separating

    float restitution = 0.3f;
    float j = -(1.0f + restitution) * velAlongNormal / totalInv;
    Vec3 impulse = normal * j;
    a.velocity -= impulse * invA;
    b.velocity += impulse * invB;

    return true;
}

} // namespace love3d
