// LOVE3D — mesh wrapper.
// Zlib license.
#include "love3d/render/Mesh.h"

namespace love3d
{

Mesh::Mesh() = default;

void Mesh::setMeshData(std::shared_ptr<MeshData> data) { data_ = std::move(data); }

void Mesh::setMaterial(std::shared_ptr<Material> mat) { material_ = std::move(mat); }

void Mesh::setInstanceTransforms(std::vector<Mat4> transforms)
{
    instances_ = std::move(transforms);
}

void Mesh::clearInstances() { instances_.clear(); }

AABB Mesh::computeWorldBounds(const Mat4 &transform) const
{
    if (!data_)
        return AABB(Vec3(0, 0, 0), Vec3(0, 0, 0));
    return data_->getBounds().transformed(transform);
}

} // namespace love3d
