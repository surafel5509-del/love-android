// LOVE3D — render list: culling + sorting + submission.
// Zlib license.
#include "love3d/render/RenderList.h"

#include <algorithm>

namespace love3d
{

RenderList::RenderList() = default;

void RenderList::add(MeshData *mesh, const Material *material, const Mat4 &world,
                     int instanceCount, bool shadow)
{
    if (!mesh)
        return;
    RenderItem item;
    item.mesh = mesh;
    item.material = material;
    item.world = world;
    item.instanceCount = instanceCount;
    item.shadow = shadow;
    item.worldBounds = mesh->getBounds().transformed(world);
    item.transparent = material && material->transparent;
    items_.push_back(std::move(item));
}

void RenderList::add(MeshData *mesh, const Material *material, const Mat4 &world,
                     const AABB &bounds, int instanceCount, bool shadow)
{
    if (!mesh)
        return;
    RenderItem item;
    item.mesh = mesh;
    item.material = material;
    item.world = world;
    item.instanceCount = instanceCount;
    item.shadow = shadow;
    item.worldBounds = bounds.transformed(world);
    item.transparent = material && material->transparent;
    items_.push_back(std::move(item));
}

std::vector<RenderItem> RenderList::cull(const Camera &camera) const
{
    std::vector<RenderItem> visible;
    const Frustum &f = camera.frustum;

    for (const RenderItem &it : items_)
    {
        if (it.worldBounds.min.x > it.worldBounds.max.x)
            continue; // degenerate

        // Fast sphere rejection using the bounding-sphere radius derived from
        // the AABB, then the full AABB-vs-frustum test.
        Vec3 c = it.worldBounds.center();
        float r = it.worldBounds.halfExtents().length();
        if (!f.intersectsSphere(c, r))
            continue;

        Frustum::Result r2 = f.intersects(it.worldBounds);
        if (r2 == Frustum::Result::OUTSIDE)
            continue;

        // Camera-space depth for sorting (use the bounds center).
        Vec3 viewCenter = c.transform(camera.view);
        float depth = -viewCenter.z;
        RenderItem copy = it;
        copy.depth = depth;
        visible.push_back(std::move(copy));
    }

    // Opaque front-to-back (smaller depth first), transparent back-to-front.
    auto key = [](const RenderItem &it) { return it.depth; };
    std::stable_sort(visible.begin(), visible.end(),
                     [&](const RenderItem &a, const RenderItem &b) {
                         if (a.transparent != b.transparent)
                             return a.transparent < b.transparent; // opaque first
                         if (a.transparent)
                             return key(a) > key(b); // far first
                         return key(a) < key(b); // near first
                     });
    return visible;
}

void RenderList::submit(RenderDevice &device, const Camera &camera)
{
    auto visible = cull(camera);

    // Opaque pass first (depth write + no blend).
    device.setBlendMode(BlendMode::OPAQUE);
    for (const RenderItem &it : visible)
    {
        if (it.transparent)
            break;
        DrawCall call;
        call.mesh = it.mesh;
        call.material = it.material;
        call.transform = it.world;
        call.instanceCount = it.instanceCount;
        call.sortKey = it.depth;
        device.draw(call);
    }

    // Transparent pass (depth write off, alpha blend, back-to-front).
    device.setBlendMode(BlendMode::ALPHA);
    bool any = false;
    for (const RenderItem &it : visible)
    {
        if (!it.transparent)
            continue;
        any = true;
        DrawCall call;
        call.mesh = it.mesh;
        call.material = it.material;
        call.transform = it.world;
        call.instanceCount = it.instanceCount;
        call.sortKey = it.depth;
        device.draw(call);
    }
    if (!any)
        device.setBlendMode(BlendMode::OPAQUE);
}

void RenderList::clear() { items_.clear(); }

} // namespace love3d
