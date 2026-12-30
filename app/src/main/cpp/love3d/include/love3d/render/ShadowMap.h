// LOVE3D — shadow map configuration + light shadow matrix (CPU math).
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

namespace love3d
{

struct ShadowMapConfig
{
    int resolution = 1024;
    bool enabled = true;
    // Orthographic bounds for a directional light's shadow frustum.
    float bounds = 50.0f;
    float near = 0.5f;
    float far = 200.0f;
};

// Computes the light-space matrix used to render the shadow map and to sample it.
class ShadowMap
{
public:
    ShadowMapConfig config;

    // Direction of the light (points FROM the scene TO the light).
    Vec3 lightDirection{0.5f, -1.0f, 0.3f};
    Vec3 lightTarget{0, 0, 0};

    // Recomputed shadow matrix (light view * ortho projection), column-major.
    Mat4 matrix = Mat4::identity();
    bool dirty = true;

    // Light position (derived from direction at a fixed distance).
    Vec3 lightPosition;

    void setLight(const Vec3 &direction, const Vec3 &target);
    void update(const AABB &sceneBounds);

    // Transform a world-space point into shadow-map clip space.
    Vec4 clipSpacePosition(const Vec3 &worldPos) const;
};

} // namespace love3d
