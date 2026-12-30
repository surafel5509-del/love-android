// LOVE3D — MeshData implementation.
// Zlib license.
#include "love3d/render/MeshData.h"

#include <algorithm>

namespace love3d
{

void MeshData::computeBounds() const
{
    if (positions.empty() || !boundsDirty)
        return;
    std::vector<Vec3> pts;
    pts.reserve(positions.size() / 3);
    for (size_t i = 0; i + 2 < positions.size(); i += 3)
        pts.emplace_back(positions[i], positions[i + 1], positions[i + 2]);
    bounds = AABB::fromPoints(pts);
    boundsDirty = false;
}

const AABB &MeshData::getBounds() const
{
    if (boundsDirty)
        computeBounds();
    return bounds;
}

} // namespace love3d
