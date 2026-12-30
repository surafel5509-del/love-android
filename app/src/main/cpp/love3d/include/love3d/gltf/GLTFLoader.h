// LOVE3D — glTF 2.0 / GLB importer.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"
#include "love3d/render/MeshData.h"

#include <cstdint>
#include <string>
#include <vector>

namespace love3d
{

class Scene;

struct GLTFResult
{
    std::vector<MeshAsset> meshes;     // one MeshAsset per glTF mesh
    std::vector<Mat4> nodeLocalMatrices; // per-node local transforms (index = node index)
    std::vector<std::string> nodeNames;
    std::string sceneName;
    int rootNodeIndex = -1;
};

class GLTFLoader
{
public:
    // Load a binary GLB (the entire file as bytes).
    static bool loadGLB(const std::vector<uint8_t> &data, GLTFResult &out, std::string &error);

    // Load a .gltf JSON document with external buffers provided by index
    // (buffer i -> data). Buffers may also be embedded as base64 in the JSON.
    static bool loadGLTF(const std::string &jsonText,
                         const std::vector<std::vector<uint8_t>> &externalBuffers,
                         GLTFResult &out, std::string &error);

    // Convenience: load GLB from a file path.
    static bool loadGLBFile(const std::string &path, GLTFResult &out, std::string &error);

    // Build a Scene from a parsed result (one entity per mesh node).
    static void buildScene(Scene &scene, const GLTFResult &result);
};

} // namespace love3d
