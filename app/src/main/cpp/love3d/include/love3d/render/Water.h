// LOVE3D — water surface.
//
// A flat water plane with animated vertex displacement (sum of sine waves),
// material properties and CPU-side height sampling used for reflections,
// refraction and buoyancy. The GLES backend uploads the generated mesh; the
// CPU sampler is testable.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"
#include "love3d/render/Material.h"

namespace love3d
{

struct Wave
{
    Vec2 direction; // normalized in XZ
    float frequency;
    float amplitude;
    float speed;
};

struct Water
{
    float size = 100.0f;       // plane side length
    int resolution = 32;       // grid resolution
    Vec3 position{0, 0, 0};
    Vec3 color{0.1f, 0.3f, 0.5f};
    float opacity = 0.7f;
    float roughness = 0.1f;
    float metallic = 0.0f;
    bool animated = true;
    std::vector<Wave> waves;
    float time = 0.0f;

    Water();

    // Height of the water surface at world (x, z) at the current time.
    float heightAt(float x, float z) const;

    // Surface normal at (x, z) (finite differences of heightAt).
    Vec3 normalAt(float x, float z) const;

    // Advance the wave simulation.
    void update(float dt);

    Material toMaterial() const;
};

} // namespace love3d
