// LOVE3D — mesh geometry data (CPU-side, no GPU dependency).
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

#include <cstdint>
#include <string>
#include <vector>

namespace love3d
{

// Primitive topology.
enum class PrimitiveType
{
    TRIANGLES,
    TRIANGLE_STRIP,
    LINES,
    LINE_STRIP,
    POINTS,
};

// CPU-side mesh geometry. Attributes are stored as flat float/uint16/uint32
// arrays. A mesh may carry multiple primitives; this structure holds one
// primitive (the common case for glTF meshes with one material).
struct MeshData
{
    std::vector<float> positions;     // 3 floats per vertex
    std::vector<float> normals;       // 3 floats per vertex (optional)
    std::vector<float> uvs;           // 2 floats per vertex (optional, TEXCOORD_0)
    std::vector<float> colors;        // 4 floats per vertex (optional)
    std::vector<float> joints;        // 4 uint per vertex (skin joints, optional)
    std::vector<float> weights;       // 4 floats per vertex (skin weights, optional)
    std::vector<uint32_t> indices;    // index buffer (uint32; uint16 supported via flag)

    PrimitiveType primitive = PrimitiveType::TRIANGLES;
    bool hasIndices = true;
    std::string material;             // material name / index reference

    // Cached bounds.
    mutable AABB bounds;
    mutable bool boundsDirty = true;

    size_t getVertexCount() const { return positions.size() / 3; }
    size_t getIndexCount() const { return indices.size(); }

    // Recompute the AABB from positions.
    void computeBounds() const;
    const AABB &getBounds() const;
};

// A named mesh asset (one glTF mesh may produce several MeshData primitives).
struct MeshAsset
{
    std::string name;
    std::vector<MeshData> primitives;
};

} // namespace love3d
