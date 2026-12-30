#include "test_framework.h"
#include "love3d/device/Capabilities.h"

using namespace love3d;

TEST(caps_gles3_detection)
{
    Capabilities c = detectCapabilities("3.2", {});
    CHECK(c.gles3);
    CHECK(c.glVersionMajor == 3);
    CHECK(c.glVersionMinor == 2);
    CHECK(c.supportsInstancing);
    CHECK(c.supportsVAO);
    CHECK(c.supports32bitIndices);
    CHECK(c.supportsDepthTextures);
    CHECK(c.supportsShadowMaps);
    CHECK(c.supportsPBR);
}

TEST(caps_gles2_limited)
{
    Capabilities c = detectCapabilities("2.0", {
        "GL_OES_vertex_array_object",
        "GL_OES_texture_float",
        "GL_OES_element_index_uint",
        "GL_OES_depth_texture",
        "GL_ANGLE_instanced_arrays",
    });
    CHECK(c.gles2);
    CHECK(!c.gles3);
    CHECK(c.supportsInstancing);
    CHECK(c.supportsVAO);
    CHECK(c.supports32bitIndices);
    CHECK(c.supportsDepthTextures);
    CHECK(c.supportsShadowMaps);
    // PBR requires ES3 specifically.
    CHECK(!c.supportsPBR);
}

TEST(caps_extensions_lookup)
{
    std::vector<std::string> ext = {"GL_OES_texture_float", "GL_EXT_s3tc"};
    CHECK(hasExtension(ext, "GL_OES_texture_float"));
    CHECK(!hasExtension(ext, "GL_MISSING"));

    Capabilities c = detectCapabilities("3.0", ext);
    CHECK(c.supportsS3TC);
    CHECK(c.supportsFloatTextures);
}

TEST(caps_compute_shader)
{
    Capabilities c30 = detectCapabilities("3.0", {});
    CHECK(!c30.supportsComputeShaders);
    Capabilities c31 = detectCapabilities("3.1", {});
    CHECK(c31.supportsComputeShaders);
    Capabilities c40 = detectCapabilities("4.0", {});
    CHECK(c40.supportsComputeShaders);
}

TEST(caps_tier)
{
    // Default ES3 capabilities use a 4096 texture size => MEDIUM tier.
    Capabilities c = detectCapabilities("3.2", {});
    CHECK(c.tier == Capabilities::Tier::MEDIUM);
    // ES2 is always LOW tier.
    Capabilities c2 = detectCapabilities("2.0", {});
    CHECK(c2.tier == Capabilities::Tier::LOW);
}

TEST(caps_summary_nonempty)
{
    Capabilities c = detectCapabilities("3.2", {});
    CHECK(!c.summary().empty());
}
