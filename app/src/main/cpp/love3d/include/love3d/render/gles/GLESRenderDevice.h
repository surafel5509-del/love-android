// LOVE3D — OpenGL ES 3.0 render backend.
//
// Implements the RenderDevice interface on top of GLES3: GPU buffer upload,
// shader compilation/linking, PBR material rendering, shadow mapping and
// basic post-processing. Compiled only on Android (LOVE3D_HAVE_GLES).
// Zlib license.
#pragma once

#include "love3d/render/RenderDevice.h"
#include "love3d/render/MeshData.h"
#include "love3d/render/Material.h"
#include "love3d/render/Camera.h"
#include "love3d/render/Light.h"
#include "love3d/render/RenderList.h"
#include "love3d/render/Sky.h"
#include "love3d/render/ShadowMap.h"
#include "love3d/render/PostFX.h"

#include <GLES3/gl3.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace love3d
{

// GPU-side mesh: holds uploaded GL buffers keyed by MeshData so repeated
// draws of the same mesh avoid re-uploading.
struct GPUMesh
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ibo = 0;
    size_t indexCount = 0;
    GLenum indexType = GL_UNSIGNED_INT;
    bool uploaded = false;
};

struct GPUTexture
{
    GLuint handle = 0;
    int width = 0;
    int height = 0;
    bool uploaded = false;
};

// GLES3 implementation of RenderDevice.
class GLESRenderDevice : public RenderDevice
{
public:
    GLESRenderDevice();
    ~GLESRenderDevice() override;

    // Initialise the GL state and compile built-in shaders.
    bool initialize();
    void shutdown();

    // Render device overrides.
    void setViewport(int x, int y, int width, int height) override;
    void setScissor(int x, int y, int width, int height) override;
    void setCullMode(CullMode mode) override;
    void setBlendMode(BlendMode mode) override;
    void setDepthFunc(DepthFunc func) override;
    void setClearColor(const Vec4 &color) override;
    void clear(bool color, bool depth, bool stencil) override;
    void draw(const DrawCall &call) override;

    std::string name() const override { return "gles3"; }

    // Upload / cache GPU buffers for a mesh.
    GPUMesh &getGPUMesh(const MeshData &data);

    // Render a full frame: clears, shadows, opaque + transparent passes.
    void renderFrame(const Camera &camera, const RenderList &list,
                     const LightSystem &lights, const Sky &sky);

    // Framebuffer (post-processing) management.
    bool initPostFX(int width, int height);
    void bindSceneTarget(int width, int height);
    void bindPresent();

    const ShadowMap &getShadowMap() const { return shadowMap_; }

private:
    struct ShaderProgram
    {
        GLuint program = 0;
        GLint uModel = -1, uView = -1, uProj = -1, uNormal = -1;
        GLint uBaseColor = -1, uMetallic = -1, uRoughness = -1;
        GLint uEmissive = -1, uCameraPos = -1;
        GLint uLightDir = -1, uLightColor = -1, uLightIntensity = -1;
        GLint uShadowMatrix = -1, uShadowMap = -1;
        GLint uInstanceCount = -1;
    };

    ShaderProgram pbr_;
    ShaderProgram sky_;
    bool initialized_ = false;

    GPUMesh *findGPUMesh(const MeshData &data);
    GLuint compileShader(GLenum type, const char *src);
    bool linkProgram(ShaderProgram &sp, const char *vs, const char *fs);

    int viewport_[4] = {0, 0, 0, 0};
    Mat4 view_ = Mat4::identity();
    Mat4 proj_ = Mat4::identity();
    Vec3 cameraPos_{0, 0, 0};
    Vec3 lightDir_{0, -1, 0};
    Vec3 lightColor_{1, 1, 1};
    float lightIntensity_ = 1.0f;
    Mat4 shadowMatrix_ = Mat4::identity();
    GLuint shadowTextureUnit_ = 0;
    CullMode cull_ = CullMode::BACK;
    BlendMode blend_ = BlendMode::OPAQUE;
    DepthFunc depth_ = DepthFunc::LESS;
    Vec4 clearColor_{0, 0, 0, 1};

    // Post-processing.
    std::unique_ptr<PostFX> postFX_;
    GPUTexture sceneColor_;
    GPUTexture sceneDepth_;
    GPUTexture ping_;
    GPUTexture pong_;
    int targetW_ = 0, targetH_ = 0;

    ShadowMap shadowMap_;
    GLuint shadowFBO_ = 0;
    GPUTexture shadowTexture_;

    std::unordered_map<const MeshData *, GPUMesh> gpuMeshes_;
};

} // namespace love3d
