// LOVE3D — scene lighting.
//
// A small, renderer-agnostic light model that supports directional, point and
// spot lights with physically-based intensity. The CPU evaluation helpers are
// used for tests and for computing fallback shading when the GPU backend is
// unavailable.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"
#include "love3d/render/Material.h"

#include <string>
#include <vector>

namespace love3d
{

enum class LightType
{
    DIRECTIONAL,
    POINT,
    SPOT,
};

struct Light
{
    LightType type = LightType::DIRECTIONAL;
    std::string name;

    // Color/intensity (linear). For directional lights, intensity is irradiance.
    Vec3 color{1, 1, 1};
    float intensity = 1.0f;

    // Position (point/spot). For directional lights this is the direction
    // the light points (NOT normalized automatically — callers should pass a
    // normalized direction).
    Vec3 position{0, 10, 0};

    // Spot parameters.
    Vec3 direction{0, -1, 0};
    float innerAngle = 0.25f; // radians (cone half-angle, inner)
    float outerAngle = 0.35f; // radians (cone half-angle, outer)

    // Point light range (0 = infinite).
    float range = 0.0f;

    // Shadow casting flag.
    bool castShadow = false;

    // Evaluate direct irradiance at a surface point `p` with normal `n`.
    // Returns the light color scaled by intensity and the geometric falloff.
    Vec3 evaluate(const Vec3 &p, const Vec3 &n) const;
};

// A collection of lights with helper queries used by the renderer and tests.
struct LightSystem
{
    std::vector<Light> lights;

    void add(const Light &l) { lights.push_back(l); }
    void clear() { lights.clear(); }

    // Total direct diffuse contribution to a point with normal `n`.
    Vec3 evaluate(const Vec3 &p, const Vec3 &n) const;

    size_t count() const { return lights.size(); }
};

} // namespace love3d
