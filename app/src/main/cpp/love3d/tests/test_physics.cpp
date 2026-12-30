#include "test_framework.h"
#include "love3d/physics3d/Physics.h"

using namespace love3d;

TEST(physics_shape_bounds)
{
    CollisionShape box;
    box.type = ShapeType::BOX;
    box.boxHalf = Vec3(1, 2, 3);
    AABB b = shapeBounds(box, Vec3(10, 10, 10));
    CHECK_NEAR(b.min.x, 9, 1e-5);
    CHECK_NEAR(b.max.x, 11, 1e-5);
    CHECK_NEAR(b.min.y, 8, 1e-5);
    CHECK_NEAR(b.max.z, 13, 1e-5);

    CollisionShape sphere;
    sphere.type = ShapeType::SPHERE;
    sphere.radius = 2.0f;
    AABB s = shapeBounds(sphere, Vec3(0, 0, 0));
    CHECK_NEAR(s.max.x, 2, 1e-5);
    CHECK_NEAR(s.min.z, -2, 1e-5);
}

TEST(physics_rigidbody_mass)
{
    RigidBody b;
    b.setMass(2.0f);
    CHECK_NEAR(b.invMass, 0.5, 1e-5);
    b.isStatic = true;
    b.setMass(2.0f);
    CHECK_EQ(b.invMass, 0.0f);
}

TEST(physics_gravity_integration)
{
    World world;
    RigidBody b;
    b.shape.type = ShapeType::SPHERE;
    b.shape.radius = 0.5f;
    b.setMass(1.0f);
    b.position = Vec3(0, 10, 0);
    world.addBody(&b);

    // Step with gravity; velocity should accumulate downward.
    // (0.999 linear damping per step slightly reduces the accumulated velocity.)
    world.step(0.1f, Vec3(0, -10, 0));
    CHECK_NEAR(b.velocity.y, -0.999, 1e-2);
    CHECK_NEAR(b.position.y, 10 - 1.0 * 0.1f, 1e-2);

    world.step(0.1f, Vec3(0, -10, 0));
    CHECK_NEAR(b.velocity.y, -1.997, 1e-2);
}

TEST(physics_sphere_collision)
{
    RigidBody a, b;
    a.shape.type = ShapeType::SPHERE; a.shape.radius = 1.0f;
    b.shape.type = ShapeType::SPHERE; b.shape.radius = 1.0f;
    a.position = Vec3(0, 0, 0);
    b.position = Vec3(1.5, 0, 0); // overlapping (distance 1.5 < 2)
    a.bounds = shapeBounds(a.shape, a.position);
    b.bounds = shapeBounds(b.shape, b.position);
    CHECK(World::collides(a, b));

    // Resolve: they should be pushed apart along x.
    a.invMass = 1.0f; b.invMass = 1.0f;
    bool resolved = World::resolveCollision(a, b);
    CHECK(resolved);
    CHECK(a.position.x < 0.0f);
    CHECK(b.position.x > 1.5f);
}

TEST(physics_sphere_separating_no_collision)
{
    RigidBody a, b;
    a.shape.type = ShapeType::SPHERE; a.shape.radius = 1.0f;
    b.shape.type = ShapeType::SPHERE; b.shape.radius = 1.0f;
    a.position = Vec3(0, 0, 0);
    b.position = Vec3(5, 0, 0);
    a.bounds = shapeBounds(a.shape, a.position);
    b.bounds = shapeBounds(b.shape, b.position);
    CHECK(!World::collides(a, b));
}

TEST(physics_bvh_build_and_query)
{
    std::vector<AABB> items;
    for (int i = 0; i < 8; ++i)
        items.push_back(AABB(Vec3(i * 10.0f, 0, 0), Vec3(i * 10.0f + 1, 1, 1)));

    BVH bvh;
    bvh.build(items);
    CHECK(bvh.leafCount() > 0);

    std::vector<int> hits;
    bvh.query(AABB(Vec3(-5, 0, 0), Vec3(25, 2, 2)), hits);
    // Should hit items 0,1,2 (and maybe 3 depending on split).
    CHECK(hits.size() >= 3);

    // Empty region.
    std::vector<int> none;
    bvh.query(AABB(Vec3(1000, 1000, 1000), Vec3(1001, 1001, 1001)), none);
    CHECK_EQ(none.size(), (size_t)0);
}

TEST(physics_world_static_does_not_move)
{
    World world;
    RigidBody ground;
    ground.isStatic = true;
    ground.shape.type = ShapeType::BOX;
    ground.shape.boxHalf = Vec3(10, 0.5f, 10);
    ground.position = Vec3(0, -0.5f, 0);
    ground.bounds = shapeBounds(ground.shape, ground.position);
    world.addBody(&ground);

    RigidBody ball;
    ball.shape.type = ShapeType::SPHERE;
    ball.shape.radius = 0.5f;
    ball.setMass(1.0f);
    ball.position = Vec3(0, 5, 0);
    world.addBody(&ball);

    for (int i = 0; i < 200; ++i)
        world.step(0.02f, Vec3(0, -9.81f, 0));

    // Ball should have fallen and settled near the ground (y ~ 0.5 + radius).
    CHECK(ball.position.y < 5.0f);
    CHECK(ball.position.y > -0.5f);
    // Ground never moves.
    CHECK_NEAR(ground.position.y, -0.5f, 1e-4);
}
