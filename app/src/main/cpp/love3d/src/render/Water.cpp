// LOVE3D — water.
// Zlib license.
#include "love3d/render/Water.h"

#include <cmath>

namespace love3d
{

Water::Water()
{
    // Default wave set: a few directional swells.
    waves.push_back(Wave{Vec2(1, 0), 0.2f, 0.3f, 1.0f});
    waves.push_back(Wave{Vec2(0, 1), 0.15f, 0.2f, 0.8f});
    waves.push_back(Wave{Vec2(1, 1), 0.35f, 0.15f, 1.4f});
}

float Water::heightAt(float x, float z) const
{
    if (!animated || waves.empty())
        return position.y;
    float h = position.y;
    for (const Wave &w : waves)
    {
        Vec2 d = Vec2(w.direction.x, w.direction.y);
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 1e-6f)
            continue;
        d = d / len;
        float phase = (d.x * x + d.y * z) * w.frequency + time * w.speed;
        h += std::sin(phase) * w.amplitude;
    }
    return h;
}

Vec3 Water::normalAt(float x, float z) const
{
    float eps = size / (float)(resolution * 2);
    float hL = heightAt(x - eps, z);
    float hR = heightAt(x + eps, z);
    float hD = heightAt(x, z - eps);
    float hU = heightAt(x, z + eps);
    return Vec3(hL - hR, 2.0f * eps, hD - hU).normalized();
}

void Water::update(float dt)
{
    time += dt;
}

Material Water::toMaterial() const
{
    Material m;
    m.baseColor = color;
    m.alpha = opacity;
    m.roughness = roughness;
    m.metallic = metallic;
    m.transparent = true;
    return m;
}

} // namespace love3d
