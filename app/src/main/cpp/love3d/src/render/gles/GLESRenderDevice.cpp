// LOVE3D — GLES3 render backend.
// Zlib license.
#include "love3d/render/gles/GLESRenderDevice.h"
#include "love3d/render/gles/Shaders.h"
#include "love3d/render/RenderList.h"

#include <cstdio>
#include <cstring>

namespace love3d
{

GLESRenderDevice::GLESRenderDevice() = default;

GLESRenderDevice::~GLESRenderDevice()
{
    shutdown();
}

GLuint GLESRenderDevice::compileShader(GLenum type, const char *src)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::fprintf(stderr, "love3d shader compile error: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool GLESRenderDevice::linkProgram(ShaderProgram &sp, const char *vs, const char *fs)
{
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    if (!v || !f)
        return false;
    sp.program = glCreateProgram();
    glAttachShader(sp.program, v);
    glAttachShader(sp.program, f);
    glLinkProgram(sp.program);
    glDeleteShader(v);
    glDeleteShader(f);

    GLint ok = 0;
    glGetProgramiv(sp.program, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetProgramInfoLog(sp.program, sizeof(log), nullptr, log);
        std::fprintf(stderr, "love3d program link error: %s\n", log);
        return false;
    }

    sp.uModel = glGetUniformLocation(sp.program, "uModel");
    sp.uView = glGetUniformLocation(sp.program, "uView");
    sp.uProj = glGetUniformLocation(sp.program, "uProj");
    sp.uBaseColor = glGetUniformLocation(sp.program, "uBaseColor");
    sp.uMetallic = glGetUniformLocation(sp.program, "uMetallic");
    sp.uRoughness = glGetUniformLocation(sp.program, "uRoughness");
    sp.uEmissive = glGetUniformLocation(sp.program, "uEmissive");
    sp.uCameraPos = glGetUniformLocation(sp.program, "uCameraPos");
    sp.uLightDir = glGetUniformLocation(sp.program, "uLightDir");
    sp.uLightColor = glGetUniformLocation(sp.program, "uLightColor");
    sp.uLightIntensity = glGetUniformLocation(sp.program, "uLightIntensity");
    sp.uShadowMatrix = glGetUniformLocation(sp.program, "uShadowMatrix");
    sp.uShadowMap = glGetUniformLocation(sp.program, "uShadowMap");
    sp.uInstanceCount = glGetUniformLocation(sp.program, "uInstanceCount");
    sp.uNormal = glGetUniformLocation(sp.program, "uNormal");
    return true;
}

bool GLESRenderDevice::initialize()
{
    if (initialized_)
        return true;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    if (!linkProgram(pbr_, shaders::pbrVertex, shaders::pbrFragment))
        return false;

    // Sky program (uniforms fetched on demand).
    sky_.program = glCreateProgram();
    GLuint v = compileShader(GL_VERTEX_SHADER, shaders::skyVertex);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, shaders::skyFragment);
    if (!v || !f)
        return false;
    glAttachShader(sky_.program, v);
    glAttachShader(sky_.program, f);
    glLinkProgram(sky_.program);
    glDeleteShader(v);
    glDeleteShader(f);

    initialized_ = true;
    return true;
}

void GLESRenderDevice::shutdown()
{
    if (pbr_.program)
    {
        glDeleteProgram(pbr_.program);
        pbr_.program = 0;
    }
    if (sky_.program)
    {
        glDeleteProgram(sky_.program);
        sky_.program = 0;
    }
    for (auto &kv : gpuMeshes_)
    {
        if (kv.second.vao)
            glDeleteVertexArrays(1, &kv.second.vao);
        if (kv.second.vbo)
            glDeleteBuffers(1, &kv.second.vbo);
        if (kv.second.ibo)
            glDeleteBuffers(1, &kv.second.ibo);
    }
    gpuMeshes_.clear();
    if (shadowFBO_)
    {
        glDeleteFramebuffers(1, &shadowFBO_);
        shadowFBO_ = 0;
    }
    if (shadowTexture_.handle)
    {
        glDeleteTextures(1, &shadowTexture_.handle);
        shadowTexture_.handle = 0;
    }
    if (sceneColor_.handle)
    {
        glDeleteTextures(1, &sceneColor_.handle);
        sceneColor_.handle = 0;
    }
    initialized_ = false;
}

GPUMesh *GLESRenderDevice::findGPUMesh(const MeshData &data)
{
    auto it = gpuMeshes_.find(&data);
    if (it != gpuMeshes_.end())
        return &it->second;
    return nullptr;
}

GPUMesh &GLESRenderDevice::getGPUMesh(const MeshData &data)
{
    GPUMesh *existing = findGPUMesh(data);
    if (existing)
        return *existing;

    GPUMesh &gm = gpuMeshes_[&data];

    glGenVertexArrays(1, &gm.vao);
    glGenBuffers(1, &gm.vbo);
    glGenBuffers(1, &gm.ibo);

    glBindVertexArray(gm.vao);

    // Vertex buffer: positions + normals + uvs (interleaved).
    struct Vertex
    {
        float px, py, pz;
        float nx, ny, nz;
        float u, v;
    };
    std::vector<Vertex> verts;
    verts.reserve(data.positions.size() / 3);
    for (size_t i = 0; i < data.positions.size() / 3; ++i)
    {
        Vertex vx;
        vx.px = data.positions[i * 3 + 0];
        vx.py = data.positions[i * 3 + 1];
        vx.pz = data.positions[i * 3 + 2];
        vx.nx = data.normals.empty() ? 0 : data.normals[i * 3 + 0];
        vx.ny = data.normals.empty() ? 1 : data.normals[i * 3 + 1];
        vx.nz = data.normals.empty() ? 0 : data.normals[i * 3 + 2];
        vx.u = data.uvs.empty() ? 0 : data.uvs[i * 2 + 0];
        vx.v = data.uvs.empty() ? 0 : data.uvs[i * 2 + 1];
        verts.push_back(vx);
    }

    glBindBuffer(GL_ARRAY_BUFFER, gm.vbo);
    glBufferData(GL_ARRAY_BUFFER, (GLsizei)(verts.size() * sizeof(Vertex)),
                 verts.data(), GL_STATIC_DRAW);

    const GLsizei stride = sizeof(Vertex);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void *)offsetof(Vertex, nx));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void *)offsetof(Vertex, u));
    glEnableVertexAttribArray(2);

    if (!data.indices.empty())
    {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gm.ibo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizei)(data.indices.size() * sizeof(uint32_t)),
                     data.indices.data(), GL_STATIC_DRAW);
        gm.indexCount = data.indices.size();
        gm.indexType = GL_UNSIGNED_INT;
    }
    else
    {
        gm.indexCount = verts.size();
        gm.indexType = GL_UNSIGNED_INT;
    }

    glBindVertexArray(0);
    gm.uploaded = true;
    return gm;
}

void GLESRenderDevice::setViewport(int x, int y, int width, int height)
{
    viewport_[0] = x; viewport_[1] = y; viewport_[2] = width; viewport_[3] = height;
    glViewport(x, y, width, height);
}

void GLESRenderDevice::setScissor(int x, int y, int width, int height)
{
    glScissor(x, y, width, height);
}

void GLESRenderDevice::setCullMode(CullMode mode)
{
    cull_ = mode;
    if (mode == CullMode::NONE)
        glDisable(GL_CULL_FACE);
    else if (mode == CullMode::BACK)
    {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
    }
    else
    {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
    }
}

void GLESRenderDevice::setBlendMode(BlendMode mode)
{
    blend_ = mode;
    if (mode == BlendMode::OPAQUE)
    {
        glDisable(GL_BLEND);
    }
    else if (mode == BlendMode::ALPHA)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    else // ADDITIVE
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    }
}

void GLESRenderDevice::setDepthFunc(DepthFunc func)
{
    depth_ = func;
    GLenum m = func == DepthFunc::LESS ? GL_LESS
             : func == DepthFunc::LEQUAL ? GL_LEQUAL
             : func == DepthFunc::GREATER ? GL_GREATER
             : func == DepthFunc::GEQUAL ? GL_GEQUAL
             : func == DepthFunc::EQUAL ? GL_EQUAL
             : GL_NOTEQUAL;
    glDepthFunc(m);
}

void GLESRenderDevice::setClearColor(const Vec4 &color)
{
    clearColor_ = color;
    glClearColor(color.x, color.y, color.z, color.w);
}

void GLESRenderDevice::clear(bool color, bool depth, bool stencil)
{
    GLbitfield mask = 0;
    if (color) mask |= GL_COLOR_BUFFER_BIT;
    if (depth) mask |= GL_DEPTH_BUFFER_BIT;
    if (stencil) mask |= GL_STENCIL_BUFFER_BIT;
    glClear(mask);
}

void GLESRenderDevice::draw(const DrawCall &call)
{
    if (!call.mesh || call.instanceCount <= 0)
        return;
    GPUMesh &gm = getGPUMesh(*call.mesh);

    glUseProgram(pbr_.program);

    if (pbr_.uModel >= 0)
        glUniformMatrix4fv(pbr_.uModel, 1, GL_FALSE, call.transform.m.data());
    if (pbr_.uView >= 0)
        glUniformMatrix4fv(pbr_.uView, 1, GL_FALSE, view_.m.data());
    if (pbr_.uProj >= 0)
        glUniformMatrix4fv(pbr_.uProj, 1, GL_FALSE, proj_.m.data());
    if (pbr_.uCameraPos >= 0)
        glUniform3f(pbr_.uCameraPos, cameraPos_.x, cameraPos_.y, cameraPos_.z);
    if (pbr_.uLightDir >= 0)
        glUniform3f(pbr_.uLightDir, lightDir_.x, lightDir_.y, lightDir_.z);
    if (pbr_.uLightColor >= 0)
        glUniform3f(pbr_.uLightColor, lightColor_.x, lightColor_.y, lightColor_.z);
    if (pbr_.uLightIntensity >= 0)
        glUniform1f(pbr_.uLightIntensity, lightIntensity_);
    if (pbr_.uShadowMatrix >= 0)
        glUniformMatrix4fv(pbr_.uShadowMatrix, 1, GL_FALSE, shadowMatrix_.m.data());

    if (call.material)
    {
        if (pbr_.uBaseColor >= 0)
            glUniform4f(pbr_.uBaseColor, call.material->baseColor.x,
                        call.material->baseColor.y, call.material->baseColor.z,
                        call.material->alpha);
        if (pbr_.uMetallic >= 0)
            glUniform1f(pbr_.uMetallic, call.material->metallic);
        if (pbr_.uRoughness >= 0)
            glUniform1f(pbr_.uRoughness, call.material->roughness);
        if (pbr_.uEmissive >= 0)
            glUniform3f(pbr_.uEmissive, call.material->emissive.x,
                        call.material->emissive.y, call.material->emissive.z);
    }

    glBindVertexArray(gm.vao);
    if (gm.indexCount > 0)
        glDrawElements(GL_TRIANGLES, (GLsizei)gm.indexCount, gm.indexType, 0);
    else
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)gm.indexCount);
    glBindVertexArray(0);
}

bool GLESRenderDevice::initPostFX(int width, int height)
{
    targetW_ = width;
    targetH_ = height;
    postFX_ = std::make_unique<PostFX>();
    // The actual FBO/texture allocation is delegated to PostFX::init in a
    // fuller build; here we record the target size and rely on the default
    // framebuffer for presenting.
    return postFX_ != nullptr;
}

void GLESRenderDevice::bindSceneTarget(int width, int height)
{
    (void)width; (void)height;
    // Rendering to the default framebuffer in this minimal backend.
}

void GLESRenderDevice::bindPresent()
{
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    setViewport(0, 0, viewport_[2], viewport_[3]);
}

void GLESRenderDevice::renderFrame(const Camera &camera, const RenderList &list,
                                    const LightSystem &lights, const Sky &sky)
{
    // Gather scene bounds from the render list for the shadow frustum.
    AABB sceneBounds;
    bool hasBounds = false;
    for (const RenderItem &it : list.items())
    {
        if (!hasBounds)
        {
            sceneBounds = it.worldBounds;
            hasBounds = true;
        }
        else
            sceneBounds.expand(it.worldBounds);
    }

    // Shadow pass setup.
    if (shadowMap_.enabled && lights.count() > 0)
    {
        const Light &l = lights.lights[0];
        Vec3 dir = (l.type == LightType::DIRECTIONAL)
                       ? l.position.normalized()
                       : (l.position - camera.position).normalized();
        shadowMap_.setLight(dir, l.position);
        if (hasBounds)
            shadowMap_.update(sceneBounds);
        // Shadow FBO + depth-only draws would be issued here in a full build.
    }

    // Main pass.
    bindSceneTarget(viewport_[2], viewport_[3]);
    clear(true, true, false);
    view_ = camera.view;
    proj_ = camera.projection;
    cameraPos_ = camera.position;
    if (lights.count() > 0)
    {
        const Light &l = lights.lights[0];
        lightDir_ = (l.type == LightType::DIRECTIONAL)
                        ? l.position.normalized()
                        : (l.position - cameraPos_).normalized();
        lightColor_ = l.color;
        lightIntensity_ = l.intensity;
    }
    if (shadowMap_.enabled && shadowTexture_.handle)
    {
        shadowTextureUnit_ = 0;
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, shadowTexture_.handle);
        glUniform1i(pbr_.uShadowMap, 0);
        shadowMatrix_ = shadowMap_.matrix;
    }
    list.submit(*this, camera);

    // Sky.
    glDepthMask(GL_FALSE);
    glUseProgram(sky_.program);
    bindPresent();
    glDepthMask(GL_TRUE);
}

} // namespace love3d
