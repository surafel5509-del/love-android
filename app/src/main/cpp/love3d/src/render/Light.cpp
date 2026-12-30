// LOVE3D — lighting system.
// Zlib license.
#include "love3d/render/Light.h"

#include <cmath>

namespace love3d
{

Vec3 Light::evaluate(const Vec3 &p, const Vec3 &n) const
{
    Vec3 toLight;
    float attenuation = 1.0f;

    if (type == LightType::DIRECTIONAL)
    {
        // `position` holds the (normalized) light direction.
        toLight = position.normalized();
        // No distance attenuation for directional lights.
    }
    else
    {
        toLight = position - p;
        float dist = toLight.length();
        if (dist < 1e-6f)
            return color * intensity;
        toLight = toLight / dist;

        if (range > 0.0f)
        {
            // Smooth distance falloff: 1 at the light, 0 at `range`.
            float t = 1.0f - (dist / range);
            t = t * t;
            attenuation = t;
        }

        if (type == LightType::SPOT)
        {
            // Cone attenuation using the light's direction (pointing from the
            // light toward its target along -direction).
            float cosTheta = (-toLight).dot(direction.normalized());
            float inner = std::cos(innerAngle);
            float outer = std::cos(outerAngle);
            if (cosTheta <= outer)
                return Vec3(0, 0, 0); // fully outside the cone
            if (cosTheta >= inner)
                attenuation *= 1.0f; // fully inside
            else
            {
                float f = (cosTheta - outer) / (inner - outer);
                attenuation *= f * f;
            }
        }
    }

    float ndl = std::max(0.0f, n.dot(toLight));
    return color * intensity * attenuation * ndl;
}

Vec3 LightSystem::evaluate(const Vec3 &p, const Vec3 &n) const
{
    Vec3 total(0, 0, 0);
    for (const Light &l : lights)
        total += l.evaluate(p, n);
    return total;
}

} // namespace love3d
