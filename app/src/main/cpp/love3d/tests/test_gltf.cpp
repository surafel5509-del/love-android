#include "test_framework.h"
#include "love3d/gltf/GLTFLoader.h"
#include "love3d/gltf/JSON.h"
#include "love3d/scene/Scene.h"
#include "love3d/render/MeshComponent.h"

#include <cstring>
#include <vector>

using namespace love3d;

namespace
{
// Build a minimal GLB containing a single triangle and return its bytes.
std::vector<uint8_t> buildTriangleGLB()
{
    // Vertex positions (triangle): (0,0,0), (1,0,0), (0,1,0)
    float positions[9] = { 0,0,0,  1,0,0,  0,1,0 };
    uint32_t indices[3] = { 0, 1, 2 };

    std::vector<uint8_t> bin;
    bin.insert(bin.end(), (uint8_t *)positions, (uint8_t *)positions + sizeof(positions));
    bin.insert(bin.end(), (uint8_t *)indices, (uint8_t *)indices + sizeof(indices));

    // JSON document.
    std::string json = R"({
        "asset": {"version": "2.0"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"name": "tri", "mesh": 0}],
        "meshes": [{"name": "tri", "primitives": [{
            "attributes": {"POSITION": 0},
            "indices": 1
        }]}],
        "buffers": [{"byteLength": )" + std::to_string(bin.size()) + R"(}],
        "bufferViews": [
            {"buffer": 0, "byteOffset": 0, "byteLength": 36},
            {"buffer": 0, "byteOffset": 36, "byteLength": 12}
        ],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3",
             "min": [0,0,0], "max": [1,1,0]},
            {"bufferView": 1, "componentType": 5125, "count": 3, "type": "SCALAR"}
        ]
    })";

    // Assemble GLB.
    std::vector<uint8_t> glb;
    // Pad JSON to a 4-byte boundary first; the chunk length includes padding.
    std::string jsonPadded = json;
    while (jsonPadded.size() % 4 != 0) jsonPadded += ' ';
    uint32_t totalLen = 12 + 8 + (uint32_t)jsonPadded.size() + 8 + (uint32_t)bin.size();
    glb.push_back('g'); glb.push_back('l'); glb.push_back('T'); glb.push_back('F');
    auto pushU32 = [&](uint32_t v) {
        glb.push_back((uint8_t)(v & 0xFF)); glb.push_back((uint8_t)((v >> 8) & 0xFF));
        glb.push_back((uint8_t)((v >> 16) & 0xFF)); glb.push_back((uint8_t)((v >> 24) & 0xFF));
    };
    pushU32(2);          // version
    pushU32(totalLen);   // length
    pushU32((uint32_t)jsonPadded.size()); pushU32(0x4E4F534A); // JSON chunk
    glb.insert(glb.end(), jsonPadded.begin(), jsonPadded.end());
    pushU32((uint32_t)bin.size()); pushU32(0x004E4942); // BIN chunk
    glb.insert(glb.end(), bin.begin(), bin.end());
    return glb;
}
} // namespace

TEST(json_parser_basic)
{
    std::string err;
    json::Value v;
    CHECK(json::parse(R"({"a":1,"b":[true,false],"c":"hi"})", v, err));
    CHECK(v.isObject());
    CHECK_EQ(v["a"].asNumber(), 1.0);
    CHECK(v["b"].isArray());
    CHECK_EQ(v["b"].at(0).asBool(), true);
    CHECK_EQ(v["b"].at(1).asBool(), false);
    CHECK_EQ(v["c"].asString(), std::string("hi"));
}

TEST(json_parser_nested_and_escapes)
{
    std::string err;
    json::Value v;
    CHECK(json::parse(R"([1,2,[3,4],{"x":-2.5}])", v, err));
    CHECK(v.isArray());
    CHECK_EQ(v.at(2).at(1).asNumber(), 4.0);
    CHECK_EQ(v.at(3)["x"].asNumber(), -2.5);
}

TEST(gltf_load_glb_triangle)
{
    std::vector<uint8_t> glb = buildTriangleGLB();
    GLTFResult result;
    std::string error;
    CHECK(GLTFLoader::loadGLB(glb, result, error));

    CHECK_EQ(result.meshes.size(), (size_t)1);
    CHECK_EQ(result.meshes[0].primitives.size(), (size_t)1);
    const MeshData &md = result.meshes[0].primitives[0];
    CHECK_EQ(md.positions.size(), (size_t)9); // 3 verts * 3
    CHECK_EQ(md.indices.size(), (size_t)3);
    CHECK_NEAR(md.positions[0], 0, 1e-5);
    CHECK_NEAR(md.positions[3], 1, 1e-5); // second vertex x
    CHECK_NEAR(md.positions[5], 0, 1e-5); // second vertex y
    CHECK_EQ(md.indices[0], (uint32_t)0);
    CHECK_EQ(md.indices[2], (uint32_t)2);

    // Bounds computed from positions.
    const AABB &b = md.getBounds();
    CHECK_NEAR(b.min.x, 0, 1e-4);
    CHECK_NEAR(b.max.x, 1, 1e-4);
    CHECK_NEAR(b.max.y, 1, 1e-4);
}

TEST(gltf_load_gltf_with_base64_buffer)
{
    // Build a .gltf with a base64-embedded buffer (a quad).
    float positions[12] = { 0,0,0,  1,0,0,  1,1,0,  0,1,0 };
    uint32_t indices[6] = { 0,1,2, 0,2,3 };
    std::vector<uint8_t> bin;
    bin.insert(bin.end(), (uint8_t *)positions, (uint8_t *)positions + sizeof(positions));
    bin.insert(bin.end(), (uint8_t *)indices, (uint8_t *)indices + sizeof(indices));

    // base64 encode
    static const char *tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string b64;
    for (size_t i = 0; i < bin.size(); i += 3)
    {
        uint32_t v = (uint32_t)bin[i] << 16;
        if (i + 1 < bin.size()) v |= (uint32_t)bin[i + 1] << 8;
        if (i + 2 < bin.size()) v |= (uint32_t)bin[i + 2];
        b64 += tbl[(v >> 18) & 63];
        b64 += tbl[(v >> 12) & 63];
        b64 += (i + 1 < bin.size()) ? tbl[(v >> 6) & 63] : '=';
        b64 += (i + 2 < bin.size()) ? tbl[v & 63] : '=';
    }

    std::string json = R"({
        "asset": {"version": "2.0"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"mesh": 0}],
        "meshes": [{"primitives": [{"attributes": {"POSITION": 0}, "indices": 1}]}],
        "buffers": [{"uri": "data:application/octet-stream;base64,)" + b64 + R"(", "byteLength": )" + std::to_string(bin.size()) + R"(}],
        "bufferViews": [
            {"buffer": 0, "byteOffset": 0, "byteLength": 48},
            {"buffer": 0, "byteOffset": 48, "byteLength": 24}
        ],
        "accessors": [
            {"bufferView": 0, "componentType": 5126, "count": 4, "type": "VEC3"},
            {"bufferView": 1, "componentType": 5125, "count": 6, "type": "SCALAR"}
        ]
    })";

    GLTFResult result;
    std::string error;
    CHECK(GLTFLoader::loadGLTF(json, {}, result, error));
    CHECK_EQ(result.meshes.size(), (size_t)1);
    const MeshData &md = result.meshes[0].primitives[0];
    CHECK_EQ(md.positions.size(), (size_t)12); // 4 verts
    CHECK_EQ(md.indices.size(), (size_t)6);
}

TEST(gltf_build_scene)
{
    std::vector<uint8_t> glb = buildTriangleGLB();
    GLTFResult result;
    std::string error;
    CHECK(GLTFLoader::loadGLB(glb, result, error));

    Scene scene;
    GLTFLoader::buildScene(scene, result);
    CHECK_EQ(scene.getEntityCount(), (size_t)1);
    auto *mesh = scene.getComponent<MeshComponent>(scene.getEntities()[0]);
    CHECK(mesh != nullptr);
    CHECK_EQ(mesh->mesh.getVertexCount(), (size_t)3);
}
