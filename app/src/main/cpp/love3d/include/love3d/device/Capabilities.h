// LOVE3D — OpenGL ES capability detection.
// Zlib license.
#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace love3d
{

// Result of probing the GPU/driver for OpenGL ES capabilities relevant to the
// 3D renderer. Detection is a pure function of the GL version string and the
// extension list, so it is fully unit-testable without a real GPU context.
struct Capabilities
{
    bool gles3 = false;          // OpenGL ES 3.0 or later
    bool gles2 = false;          // OpenGL ES 2.0
    int  glVersionMajor = 0;
    int  glVersionMinor = 0;

    int  maxTextureSize = 0;     // GL_MAX_TEXTURE_SIZE
    int  maxVertexAttribs = 0;   // GL_MAX_VERTEX_ATTRIBS
    int  maxTextureUnits = 0;    // GL_MAX_TEXTURE_IMAGE_UNITS
    int  maxVertexTextureUnits = 0; // GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS
    int  maxCubeMapSize = 0;     // GL_MAX_CUBE_MAP_TEXTURE_SIZE

    bool supportsInstancing = false;     // GL_ANGLE_instanced_arrays / ES3
    bool supportsVAO = false;            // GL_OES_vertex_array_object / ES3
    bool supportsFloatTextures = false;  // GL_OES_texture_float
    bool supportsHalfFloatTextures = false; // GL_OES_texture_half_float
    bool supports32bitIndices = false;   // GL_OES_element_index_uint / ES3
    bool supportsDepthTextures = false;  // GL_DEPTH_COMPONENT / ES3
    bool supportsShadowMaps = false;     // needs depth textures + instancing
    bool supportsPBR = false;            // ES3 + float textures + instancing
    bool supportsComputeShaders = false; // ES3.1
    bool supportsS3TC = false;           // GL_EXT_s3tc_s3tc_s3tc (DXT/BCn)
    bool supportsETC2 = false;           // GL_KHR_texture_compression or ES3
    bool supportsAnisotropic = false;    // GL_EXT_texture_filter_anisotropic

    // Quality tiers for mobile GPUs.
    enum class Tier { LOW, MEDIUM, HIGH, UNKNOWN };
    Tier tier = Tier::UNKNOWN;

    std::string summary() const;
};

// Detect capabilities from the GL version string (e.g. "3.2") and the list of
// extension names (e.g. {"GL_OES_texture_float", ...}).
Capabilities detectCapabilities(const std::string &glVersion,
                                const std::vector<std::string> &extensions);

// Convenience: does the extension list contain `name`?
bool hasExtension(const std::vector<std::string> &extensions, const std::string &name);

} // namespace love3d
