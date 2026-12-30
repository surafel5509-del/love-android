// LOVE3D — PBR material (metallic-roughness workflow) + reference shading math.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

#include <string>

namespace love3d
{

struct Material
{
    std::string name;

    // Base color (linear).
    Vec3 baseColor{0.8f, 0.8f, 0.8f};
    float alpha = 1.0f;

    // Metallic-roughness workflow.
    float metallic = 0.0f;
    float roughness = 0.5f;

    // Emissive.
    Vec3 emissive{0, 0, 0};
    float emissiveIntensity = 1.0f;

    // Optional texture references (resolved by the renderer / asset manager).
    std::string baseColorTexture;
    std::string metallicRoughnessTexture;
    std::string normalTexture;
    std::string emissiveTexture;
    std::string occlusionTexture;

    // Flags.
    bool doubleSided = false;
    bool transparent = false;
    bool wireframe = false;

    // Reference CPU PBR shading (Cook-Torrance). Useful for tests and for
    // computing fallback colors when GPU rendering is unavailable.
    //   lightDir   - direction TO the light (normalized)
    //   viewDir    - direction TO the camera (normalized)
    //   halfVec    - half vector (normalized)
    //   lightColor - light color/intensity (linear)
    static Vec3 shadePBR(const Material &m,
                         const Vec3 &lightDir,
                         const Vec3 &viewDir,
                         const Vec3 &halfVec,
                         const Vec3 &lightColor);
};

} // namespace love3d
