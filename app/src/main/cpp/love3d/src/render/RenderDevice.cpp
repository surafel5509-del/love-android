// LOVE3D — render device implementations (host recorder).
// Zlib license.
#include "love3d/render/RenderDevice.h"

namespace love3d
{

void NullRenderDevice::setViewport(int x, int y, int width, int height)
{
    state_.viewport[0] = x;
    state_.viewport[1] = y;
    state_.viewport[2] = width;
    state_.viewport[3] = height;
}

void NullRenderDevice::setScissor(int x, int y, int width, int height)
{
    state_.scissor[0] = x;
    state_.scissor[1] = y;
    state_.scissor[2] = width;
    state_.scissor[3] = height;
}

void NullRenderDevice::setCullMode(CullMode mode) { state_.cull = mode; }
void NullRenderDevice::setBlendMode(BlendMode mode) { state_.blend = mode; }
void NullRenderDevice::setDepthFunc(DepthFunc func) { state_.depth = func; }
void NullRenderDevice::setClearColor(const Vec4 &color) { state_.clearColor = color; }

void NullRenderDevice::clear(bool color, bool depth, bool stencil)
{
    (void)color;
    (void)depth;
    (void)stencil;
    cleared_ = true;
}

void NullRenderDevice::draw(const DrawCall &call)
{
    drawCalls_.push_back(call);
}

void NullRenderDevice::reset()
{
    drawCalls_.clear();
    cleared_ = false;
}

} // namespace love3d
