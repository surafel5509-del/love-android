// LOVE3D — sky.
// Zlib license.
#include "love3d/render/Sky.h"

#include <cmath>

namespace love3d
{

Vec3 Sky::sample(const Vec3 &d) const
{
    // Blend between horizon and zenith based on the elevation of the view
    // direction (y component), with a smoothstep and a small sun flare.
    float elevation = clamp(d.y, -1.0f, 1.0f);
    float t = smoothstep(-0.1f, 0.6f, elevation);
    Vec3 color = horizon.lerp(zenith, t);

    // Simple sun glow: brighten toward the sun direction.
    float sun = std::max(0.0f, d.dot(sunDirection.normalized()));
    color += sunColor * std::pow(sun, 64.0f) * 0.5f;
    return color;
}

void Sky::update(float dt)
{
    if (!dynamic)
        return;
    // Rotate the sun around the Y axis slowly.
    float angle = std::atan2(sunDirection.z, sunDirection.x) + dt * 0.1f;
    float radius = std::sqrt(sunDirection.x * sunDirection.x + sunDirection.z * sunDirection.z);
    sunDirection.x = std::cos(angle) * radius;
    sunDirection.z = std::sin(angle) * radius;
    sunDirection.normalize();
}

} // namespace love3d
