// LOVE3D — GPU-ready mesh wrapper.
//
// Mesh owns vertex/index data (via MeshData) plus a Material and optional
// per-instance transforms for hardware instancing. The actual GPU buffers are
// uploaded by the GLES backend; on the host the data is validated and the
// instance transforms are computed/tested.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"
#include "love3d/render/MeshData.h"
#include "love3d/render/Material.h"

#include <memory>
#include <string>
#include <vector>

namespace love3d
{

class Mesh
{
public:
    Mesh();

    // ---- Data ------------------------------------------------------------
    void setMeshData(std::shared_ptr<MeshData> data);
    std::shared_ptr<MeshData> getMeshData() const { return data_; }

    void setMaterial(std::shared_ptr<Material> mat);
    std::shared_ptr<Material> getMaterial() const { return material_; }

    void setName(const std::string &n) { name_ = n; }
    const std::string &getName() const { return name_; }

    // ---- Instancing -----------------------------------------------------
    // Per-instance world transforms for hardware instancing. When empty the
    // mesh is drawn once with its own `transform`.
    void setInstanceTransforms(std::vector<Mat4> transforms);
    const std::vector<Mat4> &getInstanceTransforms() const { return instances_; }
    void clearInstances();
    bool isInstanced() const { return !instances_.empty(); }

    // ---- Bounds ---------------------------------------------------------
    // World-space bounds given the mesh's own transform.
    AABB computeWorldBounds(const Mat4 &transform) const;

private:
    std::shared_ptr<MeshData> data_;
    std::shared_ptr<Material> material_;
    std::string name_;
    std::vector<Mat4> instances_;
};

} // namespace love3d
