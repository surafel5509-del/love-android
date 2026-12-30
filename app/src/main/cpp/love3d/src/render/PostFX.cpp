// LOVE3D — PostFX implementation.
// Zlib license.
#include "love3d/render/PostFX.h"

#include <cmath>

namespace love3d
{

Vec3 applyExposure(const Vec3 &c, float exposure)
{
    return c * exposure;
}

Vec3 tonemapReinhard(const Vec3 &c)
{
    return Vec3(c.x / (1.0f + c.x),
                c.y / (1.0f + c.y),
                c.z / (1.0f + c.z));
}

Vec3 tonemapReinhardExtended(const Vec3 &c, float exposure)
{
    Vec3 x = c * exposure;
    float white = 1.0f;
    return Vec3((x.x * (1.0f + x.x / (white * white))) / (1.0f + x.x),
                (x.y * (1.0f + x.y / (white * white))) / (1.0f + x.y),
                (x.z * (1.0f + x.z / (white * white))) / (1.0f + x.z));
}

Vec3 tonemapACES(const Vec3 &c)
{
    // ACES filmic approximation (Narkowicz).
    auto rrt = [](float v) {
        float a = 2.51f, b = 0.03f, c = 2.43f, d = 0.59f, e = 0.14f;
        return (v * (a * v + b)) / (v * (c * v + d) + e);
    };
    return Vec3(clamp(rrt(c.x), 0.0f, 1.0f),
                clamp(rrt(c.y), 0.0f, 1.0f),
                clamp(rrt(c.z), 0.0f, 1.0f));
}

Vec3 linearToSRGB(const Vec3 &c)
{
    auto enc = [](float v) {
        v = clamp(v, 0.0f, 1.0f);
        return v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f;
    };
    return Vec3(enc(c.x), enc(c.y), enc(c.z));
}

Vec3 postProcess(const Vec3 &hdr, const PostFXSettings &settings)
{
    if (!settings.enabled)
        return linearToSRGB(hdr * settings.exposure);

    Vec3 x = applyExposure(hdr, settings.exposure);

    switch (settings.tonemap)
    {
        case TonemapType::REINHARD: x = tonemapReinhard(x); break;
        case TonemapType::REINHARD_EXTENDED: x = tonemapReinhardExtended(x, 1.0f); break;
        case TonemapType::ACES: x = tonemapACES(x); break;
        case TonemapType::NONE: break;
    }

    // Contrast around mid-grey.
    x = (x - 0.5f) * settings.contrast + 0.5f;

    // Saturation.
    if (settings.saturation != 1.0f)
    {
        float luma = x.x * 0.2126f + x.y * 0.7152f + x.z * 0.0722f;
        x = Vec3(lerp(luma, x.x, settings.saturation),
                 lerp(luma, x.y, settings.saturation),
                 lerp(luma, x.z, settings.saturation));
    }

    // Gamma / sRGB encoding.
    x = linearToSRGB(x);
    return x;
}

} // namespace love3d
