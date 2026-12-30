// LOVE3D — post-processing: HDR tone mapping + color grading (CPU math).
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

namespace love3d
{

enum class TonemapType
{
    NONE,
    REINHARD,
    REINHARD_EXTENDED,
    ACES,
};

struct PostFXSettings
{
    bool enabled = true;
    TonemapType tonemap = TonemapType::ACES;
    float exposure = 1.0f;
    float gamma = 2.2f;
    float contrast = 1.0f;
    float saturation = 1.0f;
    // Simple FXAA threshold (used by the GLSL pass).
    float fxaaThreshold = 1.0f / 128.0f;
};

// Apply exposure to an HDR color.
Vec3 applyExposure(const Vec3 &c, float exposure);

// Tone mapping operators (input is HDR, output is display-referred [0,1]).
Vec3 tonemapReinhard(const Vec3 &c);
Vec3 tonemapReinhardExtended(const Vec3 &c, float exposure);
Vec3 tonemapACES(const Vec3 &c);

// Full post-process pipeline for a single pixel (HDR -> tonemap -> gamma/grade).
Vec3 postProcess(const Vec3 &hdr, const PostFXSettings &settings);

// Convert linear sRGB to sRGB-encoded (gamma) for display.
Vec3 linearToSRGB(const Vec3 &c);

} // namespace love3d
