// LOVE3D — render list: collects drawables, culls against the camera frustum,
// and sorts them for correct transparent/opaque ordering.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"
#include "love3d/render/RenderDevice.h"
#include "love3d/render/Material.h"
#include "love3d/render/MeshData.h"
#include "love3d/render/Camera.h"

#include <vector>

namespace love3d
{

// One submittable item produced by the culling pass.
struct RenderItem
{
    MeshData *mesh = nullptr;
    const Material *material = nullptr;
    Mat4 world = Mat4::identity();
    AABB worldBounds;
    int instanceCount = 1;
    bool transparent = false;
    bool shadow = false;
    float depth = 0.0f; // camera-space depth for sorting
};

// Accumulates visible items, performs frustum culling, and emits sorted
// DrawCalls to a RenderDevice.
class RenderList
{
public:
    RenderList();

    // Add a drawable. `world` is the entity world matrix; bounds are computed
    // from the mesh if not provided.
    void add(MeshData *mesh, const Material *material, const Mat4 &world,
             int instanceCount = 1, bool shadow = false);
    void add(MeshData *mesh, const Material *material, const Mat4 &world,
             const AABB &bounds, int instanceCount = 1, bool shadow = false);

    // Cull against the camera frustum and sort. Returns the visible items.
    std::vector<RenderItem> cull(const Camera &camera) const;

    // Cull + submit to a device. Opaque items are drawn front-to-back,
    // transparent items back-to-front.
    void submit(RenderDevice &device, const Camera &camera);

    void clear();
    size_t count() const { return items_.size(); }
    const std::vector<RenderItem> &items() const { return items_; }

private:
    std::vector<RenderItem> items_;
};

} // namespace love3d
