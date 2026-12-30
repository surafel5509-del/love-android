// LOVE3D — ShadowMap implementation.
// Zlib license.
#include "love3d/render/ShadowMap.h"

#include <algorithm>

namespace love3d
{

void ShadowMap::setLight(const Vec3 &direction, const Vec3 &target)
{
    lightDirection = direction.normalized();
    lightTarget = target;
    // Place the light far away along the (negated) direction.
    lightPosition = target - lightDirection * 100.0f;
    dirty = true;
}

void ShadowMap::update(const AABB &sceneBounds)
{
    (void)sceneBounds;
    if (!dirty)
        return;

    Vec3 up = Vec3(0, 1, 0);
    if (std::abs(lightDirection.dot(up)) > 0.99f)
        up = Vec3(0, 0, 1);

    Mat4 lightView = Mat4::lookAt(lightPosition, lightTarget, up);
    float b = config.bounds;
    Mat4 lightProj = Mat4::ortho(-b, b, -b, b, config.near, config.far);
    matrix = lightProj * lightView;
    dirty = false;
}

Vec4 ShadowMap::clipSpacePosition(const Vec3 &worldPos) const
{
    return worldPos.transformClip(matrix);
}

} // namespace love3d
