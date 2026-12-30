// LOVE3D — render device abstraction.
//
// Decouples the scene/rendering front-end from the actual GPU backend. The
// engine submits draw calls through a RenderDevice; on Android this is a
// GLES3 implementation, while on the host a NullRenderDevice records calls so
// the submission pipeline (culling, sorting, instancing) can be unit tested
// without a GPU.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"
#include "love3d/render/MeshData.h"

#include <memory>
#include <string>
#include <vector>

namespace love3d
{

class Material;

enum class CullMode
{
    NONE,
    BACK,
    FRONT,
};

enum class BlendMode
{
    OPAQUE,   // no blending
    ALPHA,    // standard alpha blending
    ADDITIVE, // src + dst
};

enum class DepthFunc
{
    LESS,
    LEQUAL,
    GREATER,
    GEQUAL,
    EQUAL,
    NOTEQUAL,
};

// A single draw submission. The device applies `transform` to the mesh and
// draws `instanceCount` instances starting at `firstInstance`.
struct DrawCall
{
    MeshData *mesh = nullptr;
    const Material *material = nullptr;
    Mat4 transform = Mat4::identity();
    int instanceCount = 1;
    int firstInstance = 0;
    bool shadow = false; // submitted for the shadow pass

    // Sort key used by RenderList (opaque front-to-back, transparent back-to-front).
    float sortKey = 0.0f;
};

// Abstract GPU-agnostic device. The GLES backend implements the real calls;
// NullRenderDevice (host) records everything.
class RenderDevice
{
public:
    virtual ~RenderDevice() = default;

    virtual void setViewport(int x, int y, int width, int height) = 0;
    virtual void setScissor(int x, int y, int width, int height) = 0;
    virtual void setCullMode(CullMode mode) = 0;
    virtual void setBlendMode(BlendMode mode) = 0;
    virtual void setDepthFunc(DepthFunc func) = 0;
    virtual void setClearColor(const Vec4 &color) = 0;
    virtual void clear(bool color, bool depth, bool stencil) = 0;

    virtual void draw(const DrawCall &call) = 0;

    // Back-end description (used by Capabilities / debug UI).
    virtual std::string name() const = 0;
};

// Host-side recorder. Captures every draw call and state change so the
// submission pipeline can be asserted on without a GPU.
class NullRenderDevice : public RenderDevice
{
public:
    struct State
    {
        int viewport[4] = {0, 0, 0, 0};
        int scissor[4] = {0, 0, 0, 0};
        CullMode cull = CullMode::BACK;
        BlendMode blend = BlendMode::OPAQUE;
        DepthFunc depth = DepthFunc::LESS;
        Vec4 clearColor{0, 0, 0, 1};
    };

    void setViewport(int x, int y, int width, int height) override;
    void setScissor(int x, int y, int width, int height) override;
    void setCullMode(CullMode mode) override;
    void setBlendMode(BlendMode mode) override;
    void setDepthFunc(DepthFunc func) override;
    void setClearColor(const Vec4 &color) override;
    void clear(bool color, bool depth, bool stencil) override;
    void draw(const DrawCall &call) override;

    std::string name() const override { return "null"; }

    const State &state() const { return state_; }
    const std::vector<DrawCall> &drawCalls() const { return drawCalls_; }
    void reset();

private:
    State state_;
    std::vector<DrawCall> drawCalls_;
    bool cleared_ = false;
};

} // namespace love3d
