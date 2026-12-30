// LOVE3D — tests for terrain, water, sky.
// Zlib license.
#include "test_framework.h"
#include "love3d/terrain/Terrain.h"
#include "love3d/render/Water.h"
#include "love3d/render/Sky.h"

using namespace love3d;

TEST(terrain_generate_builds_mesh)
{
    Terrain t;
    TerrainSettings s;
    s.width = 16;
    s.size = 40.0f;
    s.maxHeight = 5.0f;
    s.octaves = 3;
    t.setSettings(s);
    t.generate();

    CHECK(t.isGenerated());
    auto mesh = t.getMesh();
    CHECK(mesh != nullptr);
    // (width)^2 vertices.
    CHECK_EQ(mesh->positions.size(), (size_t)16 * 16 * 3);
    CHECK_EQ(mesh->indices.size(), (size_t)(16 - 1) * (16 - 1) * 6);
}

TEST(terrain_height_at_within_range)
{
    Terrain t;
    TerrainSettings s;
    s.width = 8;
    s.size = 20.0f;
    s.maxHeight = 10.0f;
    s.baseHeight = 2.0f;
    t.setSettings(s);
    t.generate();

    // heightAt at a grid vertex should match the stored heightfield.
    float half = s.size * 0.5f;
    float step = s.size / (s.width - 1);
    for (int i = 0; i < s.width; ++i)
    {
        float x = (float)i * step - half;
        float z = -half; // z=0 index
        float h = t.heightAt(x, z);
        // Should be within the configured range.
        CHECK(h >= s.baseHeight - s.maxHeight - 1e-3);
        CHECK(h <= s.baseHeight + s.maxHeight + 1e-3);
    }
}

TEST(terrain_normal_points_up_on_flat)
{
    Terrain t;
    TerrainSettings s;
    s.width = 8;
    s.size = 20.0f;
    s.maxHeight = 0.0f; // flat terrain
    t.setSettings(s);
    t.generate();

    Vec3 n = t.normalAt(0, 0);
    CHECK_NEAR(n.y, 1.0f, 1e-3);
}

TEST(terrain_deterministic)
{
    Terrain a, b;
    TerrainSettings s;
    s.width = 16;
    s.maxHeight = 8.0f;
    a.setSettings(s);
    b.setSettings(s);
    a.generate();
    b.generate();
    CHECK(a.getHeights() == b.getHeights());
}

TEST(water_height_and_normal)
{
    Water w;
    w.position = Vec3(0, 1, 0);
    w.time = 0.0f;

    float h0 = w.heightAt(0, 0);
    CHECK_NEAR(h0, 1.0f, 1e-3); // no waves displaced at t=0? waves exist, so check range
    CHECK(h0 >= 0.5f && h0 <= 1.5f);

    Vec3 n = w.normalAt(0, 0);
    CHECK_NEAR(n.length(), 1.0f, 1e-3);
}

TEST(water_update_advances_time)
{
    Water w;
    float t0 = w.time;
    w.update(0.5f);
    CHECK_NEAR(w.time, t0 + 0.5f, 1e-5);
}

TEST(water_material_transparent)
{
    Water w;
    w.opacity = 0.6f;
    w.color = Vec3(0.1f, 0.2f, 0.3f);
    Material m = w.toMaterial();
    CHECK(m.transparent);
    CHECK_NEAR(m.alpha, 0.6f, 1e-5);
    CHECK_NEAR(m.baseColor.z, 0.3f, 1e-5);
}

TEST(sky_gradient)
{
    Sky sky;
    Vec3 up = sky.sample(Vec3(0, 1, 0));
    Vec3 horizon = sky.sample(Vec3(0, 0, 1));
    // Straight up should be close to the zenith color; horizon close to horizon.
    CHECK_NEAR(up.z, sky.zenith.z, 0.05);
    CHECK_NEAR(horizon.z, sky.horizon.z, 0.05);
}

TEST(sky_dynamic_sun_rotates)
{
    Sky sky;
    sky.dynamic = true;
    Vec3 before = sky.sunDirection;
    sky.update(1.0f);
    CHECK(sky.sunDirection.length() > 0.9f);
    // Direction should have changed.
    CHECK(!(sky.sunDirection.x == before.x && sky.sunDirection.z == before.z));
}
