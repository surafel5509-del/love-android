// LOVE3D — sky dome + atmospheric scattering parameters.
//
// Represents a gradient sky dome (zenith/horizon colors), a sun direction and
// the parameters used by the sky shader. CPU helpers compute the sky color for
// a view direction so it can be tested and used as a fallback.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

namespace love3d
{

struct Sky
{
    Vec3 zenith{0.2f, 0.4f, 0.8f};     // color straight up
    Vec3 horizon{0.7f, 0.8f, 0.95f};   // color at the horizon
    Vec3 sunColor{1.0f, 0.95f, 0.85f};
    Vec3 sunDirection{0.5f, 0.6f, 0.4f}; // normalized direction TO the sun
    bool dynamic = false;              // animate sun position over time

    // Evaluate the sky color for a normalized view direction (CPU fallback /
    // gradient model). `d` should be normalized.
    Vec3 sample(const Vec3 &d) const;

    // Advance the sun by `dt` seconds when dynamic is true.
    void update(float dt);
};

} // namespace love3d
