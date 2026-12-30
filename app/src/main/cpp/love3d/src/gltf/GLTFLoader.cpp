// LOVE3D — glTF/GLB loader implementation.
// Zlib license.
#include "love3d/gltf/GLTFLoader.h"
#include "love3d/gltf/JSON.h"
#include "love3d/render/MeshComponent.h"
#include "love3d/scene/Scene.h"

#include <cstring>
#include <fstream>
#include <iterator>
#include <sstream>

namespace love3d
{

namespace
{

// ---- base64 decode ---------------------------------------------------------
std::vector<uint8_t> base64Decode(const std::string &in)
{
    static int8_t table[256];
    static bool built = false;
    if (!built)
    {
        for (int i = 0; i < 256; ++i) table[i] = -1;
        for (int i = 0; i < 26; ++i) { table['A' + i] = (int8_t)i; table['a' + i] = (int8_t)(i + 26); }
        for (int i = 0; i < 10; ++i) table['0' + i] = (int8_t)(i + 52);
        table['+'] = 62; table['/'] = 63;
        built = true;
    }
    std::vector<uint8_t> out;
    out.reserve(in.size() / 4 * 3);
    int val = 0, bits = -8;
    for (unsigned char c : in)
    {
        if (c == '=') break;
        int d = table[c];
        if (d < 0) continue;
        val = (val << 6) | d;
        bits += 6;
        if (bits >= 0) { out.push_back((uint8_t)((val >> bits) & 0xFF)); bits -= 8; }
    }
    return out;
}

uint32_t rdU32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
float rdF32(const uint8_t *p) { float f; std::memcpy(&f, p, 4); return f; }

// glTF component types.
constexpr uint32_t COMP_FLOAT = 5126;
constexpr uint32_t COMP_UNSIGNED_SHORT = 5123;
constexpr uint32_t COMP_UNSIGNED_INT = 5125;

int componentsForType(const std::string &t)
{
    if (t == "SCALAR") return 1;
    if (t == "VEC2") return 2;
    if (t == "VEC3") return 3;
    if (t == "VEC4") return 4;
    if (t == "MAT4") return 16;
    return 1;
}

struct BufferView { int buffer; uint32_t byteOffset; };

// Resolve an accessor to (buffer index, byte offset) using the bufferViews table.
bool resolveAccessor(const json::Value &acc, const std::vector<BufferView> &bufferViews,
                     int &bufferIdx, uint32_t &byteOffset, std::string &error)
{
    if (!acc.isObject() || !acc.has("bufferView"))
    {
        error = "accessor missing bufferView";
        return false;
    }
    int bvIndex = (int)acc["bufferView"].asNumber(-1);
    if (bvIndex < 0 || bvIndex >= (int)bufferViews.size())
    {
        error = "bufferView index out of range";
        return false;
    }
    const BufferView &bv = bufferViews[bvIndex];
    bufferIdx = bv.buffer;
    byteOffset = bv.byteOffset + (uint32_t)acc["byteOffset"].asNumber(0);
    return true;
}

// Read a float accessor into a flat float vector.
bool readFloatAccessor(const json::Value &acc,
                       const std::vector<BufferView> &bufferViews,
                       const std::vector<std::vector<uint8_t>> &buffers,
                       std::vector<float> &out, std::string &error)
{
    int bufferIdx;
    uint32_t byteOffset;
    if (!resolveAccessor(acc, bufferViews, bufferIdx, byteOffset, error))
        return false;
    if (bufferIdx < 0 || bufferIdx >= (int)buffers.size())
    {
        error = "buffer index out of range";
        return false;
    }
    const std::vector<uint8_t> &buf = buffers[bufferIdx];
    uint32_t count = (uint32_t)acc["count"].asNumber(0);
    std::string type = acc["type"].asString();
    int comps = componentsForType(type);
    uint32_t elemOffset = byteOffset;
    out.resize((size_t)count * comps);
    for (uint32_t i = 0; i < count * (uint32_t)comps; ++i)
    {
        if (elemOffset + i * 4 + 4 > buf.size())
        {
            error = "accessor read out of buffer bounds";
            return false;
        }
        out[i] = rdF32(&buf[elemOffset + i * 4]);
    }
    return true;
}

// Read an index accessor into a uint32 index vector.
bool readIndexAccessor(const json::Value &acc,
                       const std::vector<BufferView> &bufferViews,
                       const std::vector<std::vector<uint8_t>> &buffers,
                       std::vector<uint32_t> &out, std::string &error)
{
    int bufferIdx;
    uint32_t byteOffset;
    if (!resolveAccessor(acc, bufferViews, bufferIdx, byteOffset, error))
        return false;
    if (bufferIdx < 0 || bufferIdx >= (int)buffers.size())
    {
        error = "buffer index out of range";
        return false;
    }
    const std::vector<uint8_t> &buf = buffers[bufferIdx];
    uint32_t count = (uint32_t)acc["count"].asNumber(0);
    uint32_t compType = (uint32_t)acc["componentType"].asNumber(0);
    uint32_t elemOffset = byteOffset;
    out.resize(count);
    if (compType == COMP_UNSIGNED_SHORT)
    {
        for (uint32_t i = 0; i < count; ++i)
        {
            if (elemOffset + i * 2 + 2 > buf.size()) { error = "index read OOB"; return false; }
            out[i] = (uint32_t)((uint16_t)(buf[elemOffset + i * 2] | (buf[elemOffset + i * 2 + 1] << 8)));
        }
    }
    else if (compType == COMP_UNSIGNED_INT)
    {
        for (uint32_t i = 0; i < count; ++i)
        {
            if (elemOffset + i * 4 + 4 > buf.size()) { error = "index read OOB"; return false; }
            out[i] = rdU32(&buf[elemOffset + i * 4]);
        }
    }
    else
    {
        error = "unsupported index component type";
        return false;
    }
    return true;
}
// Build a Mat4 from a glTF node's transform.
Mat4 nodeToMatrix(const json::Value &node)
{
    if (node.has("matrix") && node["matrix"].isArray())
    {
        const json::Array &m = node["matrix"].asArray();
        Mat4 mat;
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
                mat.at(c, r) = (float)m[c * 4 + r].asNumber(0);
        return mat;
    }
    Mat4 t = Mat4::identity();
    Vec3 tr{0,0,0}, sc{1,1,1};
    Quat rot{0,0,0,1};
    if (node.has("translation"))
    {
        const json::Array &a = node["translation"].asArray();
        tr = Vec3((float)a[0].asNumber(), (float)a[1].asNumber(), (float)a[2].asNumber());
    }
    if (node.has("rotation"))
    {
        const json::Array &a = node["rotation"].asArray();
        rot = Quat((float)a[0].asNumber(), (float)a[1].asNumber(), (float)a[2].asNumber(), (float)a[3].asNumber());
    }
    if (node.has("scale"))
    {
        const json::Array &a = node["scale"].asArray();
        sc = Vec3((float)a[0].asNumber(), (float)a[1].asNumber(), (float)a[2].asNumber());
    }
    return Mat4::translation(tr) * Mat4::rotation(rot) * Mat4::scaling(sc);
}

} // namespace

bool GLTFLoader::loadGLB(const std::vector<uint8_t> &data, GLTFResult &out, std::string &error)
{
    if (data.size() < 12)
    {
        error = "GLB too small";
        return false;
    }
    if (std::memcmp(data.data(), "glTF", 4) != 0)
    {
        error = "bad GLB magic";
        return false;
    }
    uint32_t version = rdU32(&data[4]);
    if (version != 2)
    {
        error = "unsupported GLB version";
        return false;
    }
    (void)rdU32(&data[8]); // total length

    std::string jsonText;
    std::vector<uint8_t> binBuffer;
    size_t offset = 12;
    while (offset + 8 <= data.size())
    {
        uint32_t chunkLen = rdU32(&data[offset]);
        uint32_t chunkType = rdU32(&data[offset + 4]);
        size_t chunkStart = offset + 8;
        if (chunkStart + chunkLen > data.size())
        {
            error = "GLB chunk out of bounds";
            return false;
        }
        if (chunkType == 0x4E4F534A) // "JSON"
            jsonText.assign((const char *)&data[chunkStart], chunkLen);
        else if (chunkType == 0x004E4942) // "BIN\0"
            binBuffer.assign(&data[chunkStart], &data[chunkStart] + chunkLen);
        offset = chunkStart + chunkLen;
    }

    std::vector<std::vector<uint8_t>> buffers;
    if (!binBuffer.empty())
        buffers.push_back(std::move(binBuffer));
    return loadGLTF(jsonText, buffers, out, error);
}

bool GLTFLoader::loadGLTF(const std::string &jsonText,
                          const std::vector<std::vector<uint8_t>> &externalBuffers,
                          GLTFResult &out, std::string &error)
{
    json::Value root;
    if (!json::parse(jsonText, root, error))
        return false;
    if (!root.isObject())
    {
        error = "glTF root is not an object";
        return false;
    }

    // Resolve buffers (external by index, or base64-embedded).
    std::vector<std::vector<uint8_t>> buffers = externalBuffers;
    const json::Array &bufferArray = root["buffers"].asArray();
    for (size_t i = 0; i < bufferArray.size(); ++i)
    {
        const json::Value &b = bufferArray[i];
        if (buffers.size() <= i)
            buffers.resize(i + 1);
        if (buffers[i].empty())
        {
            std::string uri = b["uri"].asString();
            if (uri.rfind("data:", 0) == 0)
            {
                size_t comma = uri.find(',');
                std::string meta = uri.substr(5, comma - 5);
                std::string data = uri.substr(comma + 1);
                if (meta.find(";base64") != std::string::npos)
                    buffers[i] = base64Decode(data);
            }
            // External .bin files are provided via externalBuffers by the caller.
        }
    }

    // Buffer views: index -> (buffer, byteOffset).
    std::vector<BufferView> bufferViews;
    const json::Array &bvArray = root["bufferViews"].asArray();
    bufferViews.reserve(bvArray.size());
    for (const json::Value &v : bvArray)
    {
        BufferView bv;
        bv.buffer = (int)v["buffer"].asNumber(0);
        bv.byteOffset = (uint32_t)v["byteOffset"].asNumber(0);
        bufferViews.push_back(bv);
    }

    // Accessors: index -> raw Value (for re-reading with the right type).
    const json::Array &accArray = root["accessors"].asArray();

    // Meshes -> primitives.
    const json::Array &meshArray = root["meshes"].asArray();
    out.meshes.reserve(meshArray.size());
    for (const json::Value &meshVal : meshArray)
    {
        MeshAsset mesh;
        mesh.name = meshVal["name"].asString();
        const json::Array &prims = meshVal["primitives"].asArray();
        for (const json::Value &prim : prims)
        {
            MeshData md;
            int posAcc = (int)prim["attributes"]["POSITION"].asNumber(-1);
            int normAcc = (int)prim["attributes"]["NORMAL"].asNumber(-1);
            int uvAcc = (int)prim["attributes"]["TEXCOORD_0"].asNumber(-1);
            int jointAcc = (int)prim["attributes"]["JOINTS_0"].asNumber(-1);
            int weightAcc = (int)prim["attributes"]["WEIGHTS_0"].asNumber(-1);
            int idxAcc = prim.has("indices") ? (int)prim["indices"].asNumber(-1) : -1;

            if (posAcc >= 0 && posAcc < (int)accArray.size())
            {
                if (!readFloatAccessor(accArray[posAcc], bufferViews, buffers, md.positions, error))
                    return false;
            }
            if (normAcc >= 0 && normAcc < (int)accArray.size())
                readFloatAccessor(accArray[normAcc], bufferViews, buffers, md.normals, error);
            if (uvAcc >= 0 && uvAcc < (int)accArray.size())
                readFloatAccessor(accArray[uvAcc], bufferViews, buffers, md.uvs, error);
            if (jointAcc >= 0 && jointAcc < (int)accArray.size())
                readFloatAccessor(accArray[jointAcc], bufferViews, buffers, md.joints, error);
            if (weightAcc >= 0 && weightAcc < (int)accArray.size())
                readFloatAccessor(accArray[weightAcc], bufferViews, buffers, md.weights, error);
            if (idxAcc >= 0 && idxAcc < (int)accArray.size())
            {
                if (!readIndexAccessor(accArray[idxAcc], bufferViews, buffers, md.indices, error))
                    return false;
            }
            else
            {
                // Synthesize sequential indices if absent.
                size_t vc = md.positions.size() / 3;
                md.indices.resize(vc);
                for (size_t i = 0; i < vc; ++i) md.indices[i] = (uint32_t)i;
                md.hasIndices = true;
            }
            md.computeBounds();
            mesh.primitives.push_back(std::move(md));
        }
        out.meshes.push_back(std::move(mesh));
    }

    // Nodes -> local matrices.
    const json::Array &nodeArray = root["nodes"].asArray();
    out.nodeLocalMatrices.reserve(nodeArray.size());
    out.nodeNames.reserve(nodeArray.size());
    for (const json::Value &node : nodeArray)
    {
        out.nodeLocalMatrices.push_back(nodeToMatrix(node));
        out.nodeNames.push_back(node["name"].asString());
    }

    // Root node: first node of the default scene, or node 0.
    int sceneIdx = (int)root["scene"].asNumber(0);
    const json::Array &scenes = root["scenes"].asArray();
    if (sceneIdx >= 0 && sceneIdx < (int)scenes.size())
    {
        out.sceneName = scenes[sceneIdx]["name"].asString();
        const json::Array &roots = scenes[sceneIdx]["nodes"].asArray();
        if (!roots.empty())
            out.rootNodeIndex = (int)roots[0].asNumber(0);
    }
    if (out.rootNodeIndex < 0 && !out.nodeLocalMatrices.empty())
        out.rootNodeIndex = 0;

    return true;
}

bool GLTFLoader::loadGLBFile(const std::string &path, GLTFResult &out, std::string &error)
{
    std::ifstream f(path, std::ios::binary);
    if (!f)
    {
        error = "cannot open file: " + path;
        return false;
    }
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return loadGLB(data, out, error);
}

void GLTFLoader::buildScene(Scene &scene, const GLTFResult &result)
{
    // Create one entity per mesh; use the first node transform if available.
    for (size_t mi = 0; mi < result.meshes.size(); ++mi)
    {
        Entity e = scene.createEntity();
        int nodeIdx = (int)mi;
        if (nodeIdx < (int)result.nodeLocalMatrices.size())
        {
            const Mat4 &m = result.nodeLocalMatrices[nodeIdx];
            scene.getTransform(e).setPosition(m.getTranslation());
        }
        // Extract scale (approximate from column lengths) and rotation ignored for
        // placement; full decomposition is a follow-up.
        scene.addComponent<MeshComponent>(e, result.meshes[mi].primitives.empty()
            ? MeshData{} : result.meshes[mi].primitives[0]);
    }
}

} // namespace love3d
