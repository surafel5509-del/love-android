// LOVE3D — capability detection implementation.
// Zlib license.
#include "love3d/device/Capabilities.h"

#include <algorithm>
#include <sstream>

namespace love3d
{

bool hasExtension(const std::vector<std::string> &extensions, const std::string &name)
{
    return std::find(extensions.begin(), extensions.end(), name) != extensions.end();
}

Capabilities detectCapabilities(const std::string &glVersion,
                                const std::vector<std::string> &extensions)
{
    Capabilities cap;

    // Parse "3.2" / "3.2.0" / "2.0".
    int major = 0, minor = 0;
    {
        std::istringstream iss(glVersion);
        char dot;
        if (iss >> major)
        {
            if (iss >> dot >> minor) { /* ok */ }
        }
    }
    cap.glVersionMajor = major;
    cap.glVersionMinor = minor;
    cap.gles2 = (major == 2);
    cap.gles3 = (major >= 3);

    // Sizes default to conservative ES3-ish values; a real RenderDevice fills
    // these from glGetIntegerv. They are left at 0 here so the pure function is
    // deterministic; callers may override.
    cap.maxTextureSize = 4096;
    cap.maxVertexAttribs = 16;
    cap.maxTextureUnits = 8;
    cap.maxVertexTextureUnits = 0;
    cap.maxCubeMapSize = 4096;

    cap.supportsInstancing = cap.gles3 ||
        hasExtension(extensions, "GL_ANGLE_instanced_arrays");
    cap.supportsVAO = cap.gles3 ||
        hasExtension(extensions, "GL_OES_vertex_array_object");
    cap.supportsFloatTextures = cap.gles3 ||
        hasExtension(extensions, "GL_OES_texture_float");
    cap.supportsHalfFloatTextures = cap.gles3 ||
        hasExtension(extensions, "GL_OES_texture_half_float");
    cap.supports32bitIndices = cap.gles3 ||
        hasExtension(extensions, "GL_OES_element_index_uint");
    cap.supportsDepthTextures = cap.gles3 ||
        hasExtension(extensions, "GL_DEPTH_COMPONENT") ||
        hasExtension(extensions, "GL_OES_depth_texture");

    cap.supportsShadowMaps = cap.supportsDepthTextures && cap.supportsInstancing;

    // PBR (metallic-roughness) needs ES3, float/half-float render targets for
    // HDR, and instancing for performance.
    cap.supportsPBR = cap.gles3 && cap.supportsFloatTextures && cap.supportsInstancing;

    cap.supportsComputeShaders = (major > 3) || (major == 3 && minor >= 1);

    cap.supportsS3TC = hasExtension(extensions, "GL_EXT_s3tc_s3tc_s3tc") ||
                       hasExtension(extensions, "GL_EXT_s3tc");
    cap.supportsETC2 = cap.gles3 ||
        hasExtension(extensions, "GL_KHR_texture_compression") ||
        hasExtension(extensions, "GL_EXT_sRGB8_alpha8");
    cap.supportsAnisotropic =
        hasExtension(extensions, "GL_EXT_texture_filter_anisotropic") ||
        hasExtension(extensions, "GL_EXT_texture_filter_anisotropic2");

    // Tier heuristic based on texture size and ES version.
    if (cap.gles3)
    {
        if (cap.maxTextureSize >= 8192)
            cap.tier = Capabilities::Tier::HIGH;
        else if (cap.maxTextureSize >= 4096)
            cap.tier = Capabilities::Tier::MEDIUM;
        else
            cap.tier = Capabilities::Tier::LOW;
    }
    else
    {
        cap.tier = Capabilities::Tier::LOW;
    }

    return cap;
}

std::string Capabilities::summary() const
{
    std::ostringstream os;
    os << "GLES" << glVersionMajor << "." << glVersionMinor
       << " tier=";
    switch (tier)
    {
        case Tier::LOW: os << "LOW"; break;
        case Tier::MEDIUM: os << "MEDIUM"; break;
        case Tier::HIGH: os << "HIGH"; break;
        default: os << "UNKNOWN"; break;
    }
    os << " PBR=" << (supportsPBR ? "yes" : "no")
       << " instancing=" << (supportsInstancing ? "yes" : "no")
       << " VAO=" << (supportsVAO ? "yes" : "no")
       << " shadows=" << (supportsShadowMaps ? "yes" : "no")
       << " texSize=" << maxTextureSize;
    return os.str();
}

} // namespace love3d
