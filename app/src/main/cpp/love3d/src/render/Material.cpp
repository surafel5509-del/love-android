// LOVE3D — Material (PBR) implementation.
// Zlib license.
#include "love3d/render/Material.h"

#include <cmath>

namespace love3d
{

namespace
{
float ggxDistribution(const Vec3 &n, const Vec3 &h, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;
    float ndh = std::max(n.dot(h), 0.0f);
    float denom = (ndh * ndh) * (a2 - 1.0f) + 1.0f;
    return a2 / (float)PI * (denom * denom);
}

float geometrySchlickGGX(float ndl, float roughness)
{
    float r = roughness + 1.0f;
    float k = (r * r) / 8.0f;
    return ndl / (ndl * (1.0f - k) + k);
}

float geometrySmith(const Vec3 &n, const Vec3 &l, const Vec3 &v, float roughness)
{
    float ndl = std::max(n.dot(l), 0.0f);
    float ndv = std::max(n.dot(v), 0.0f);
    return geometrySchlickGGX(ndl, roughness) * geometrySchlickGGX(ndv, roughness);
}

Vec3 fresnelSchlick(float cosT, const Vec3 &f0)
{
    return f0 + (Vec3(1.0f) - f0) * std::pow(1.0f - cosT, 5.0f);
}
} // namespace

Vec3 Material::shadePBR(const Material &m,
                        const Vec3 &lightDir,
                        const Vec3 &viewDir,
                        const Vec3 &halfVec,
                        const Vec3 &lightColor)
{
    Vec3 n = Vec3(0, 0, 1); // assumes shading done in tangent space with n=+Z
    Vec3 l = lightDir.normalized();
    Vec3 v = viewDir.normalized();
    Vec3 h = halfVec.normalized();

    float ndl = std::max(n.dot(l), 0.0f);
    float ndv = std::max(n.dot(v), 0.0f);
    if (ndl <= 0.0f || ndv <= 0.0f)
        return Vec3(0, 0, 0);

    // F0: dielectric 0.04, metal uses base color.
    Vec3 f0 = Vec3(0.04f) * (1.0f - m.metallic) + m.baseColor * m.metallic;

    float D = ggxDistribution(n, h, m.roughness);
    float G = geometrySmith(n, l, v, m.roughness);
    Vec3 F = fresnelSchlick(std::max(h.dot(v), 0.0f), f0);

    Vec3 spec = (D * G * F) / std::max(4.0f * ndl * ndv, 1e-4f);

    Vec3 kd = (Vec3(1.0f) - F) * (1.0f - m.metallic);
    Vec3 diffuse = kd * m.baseColor / (float)PI;

    Vec3 lo = (diffuse + spec) * lightColor * ndl;

    // Emissive contribution.
    lo += m.emissive * m.emissiveIntensity;

    return lo;
}

} // namespace love3d
