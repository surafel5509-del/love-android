// LOVE3D — Lua bindings implementation.
// Zlib license.
//
// Exposes the love3d engine core to Lua (Lua 5.1 / LuaJIT C API). The GPU render
// backend is not exposed here (it requires a live GLES context); the CPU core
// (math, capabilities, scene graph, physics, glTF) is fully scriptable.
#include "love3d/lua/Lua.h"

#include "love3d/L3DTypes.h"
#include "love3d/device/Capabilities.h"
#include "love3d/scene/Scene.h"
#include "love3d/scene/Prefab.h"
#include "love3d/physics3d/Physics.h"
#include "love3d/gltf/GLTFLoader.h"
#include "love3d/render/MeshComponent.h"
#include "love3d/render/RenderDevice.h"
#include "love3d/render/RenderList.h"
#include "love3d/render/Light.h"
#include "love3d/render/Mesh.h"
#include "love3d/render/Particles.h"
#include "love3d/render/Sky.h"
#include "love3d/render/Water.h"
#include "love3d/terrain/Terrain.h"
#include "love3d/asset/AssetManager.h"
#include "love3d/input/Input.h"
#include "love3d/audio/Audio.h"
#include "love3d/ai/AI.h"
#include "love3d/anim/Animation.h"

extern "C" {
#include <lauxlib.h>
#include <lualib.h>
}

#include <string>
#include <vector>

namespace love3d
{

namespace
{

// ---- Vec3 / Mat4 <-> Lua table helpers ------------------------------------
// Lua 5.1 / LuaJIT compatible replacement for luaL_setfuncs (5.3+).
void setFuncs(lua_State *L, const luaL_Reg *regs)
{
    for (const luaL_Reg *r = regs; r->name; ++r)
    {
        lua_pushcfunction(L, r->func);
        lua_setfield(L, -2, r->name);
    }
}

void pushVec3(lua_State *L, const Vec3 &v)
{
    lua_createtable(L, 3, 0);
    lua_pushnumber(L, v.x); lua_rawseti(L, -2, 1);
    lua_pushnumber(L, v.y); lua_rawseti(L, -2, 2);
    lua_pushnumber(L, v.z); lua_rawseti(L, -2, 3);
}

Vec3 readVec3(lua_State *L, int idx)
{
    luaL_checktype(L, idx, LUA_TTABLE);
    lua_rawgeti(L, idx, 1); float x = (float)luaL_checknumber(L, -1); lua_pop(L, 1);
    lua_rawgeti(L, idx, 2); float y = (float)luaL_checknumber(L, -1); lua_pop(L, 1);
    lua_rawgeti(L, idx, 3); float z = (float)luaL_checknumber(L, -1); lua_pop(L, 1);
    return Vec3(x, y, z);
}

void pushMat4(lua_State *L, const Mat4 &m)
{
    lua_createtable(L, 16, 0);
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
        {
            lua_pushnumber(L, m.at(c, r));
            lua_rawseti(L, -2, c * 4 + r + 1);
        }
}

// ---- Scene userdata ------------------------------------------------------
struct SceneUserdata
{
    Scene scene;
};

SceneUserdata *checkScene(lua_State *L, int idx)
{
    return static_cast<SceneUserdata *>(luaL_checkudata(L, idx, "love3d.scene"));
}

int sceneCreateEntity(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = s->scene.createEntity();
    // Return a lightweight handle table (id + generation).
    lua_createtable(L, 2, 0);
    lua_pushnumber(L, e.id); lua_setfield(L, -2, "id");
    lua_pushnumber(L, e.generation); lua_setfield(L, -2, "generation");
    return 1;
}

Entity readEntity(lua_State *L, int idx)
{
    luaL_checktype(L, idx, LUA_TTABLE);
    lua_getfield(L, idx, "id");
    uint32_t id = (uint32_t)luaL_checknumber(L, -1);
    lua_pop(L, 1);
    lua_getfield(L, idx, "generation");
    uint32_t gen = (uint32_t)luaL_checknumber(L, -1);
    lua_pop(L, 1);
    return Entity(id, gen);
}

void pushEntity(lua_State *L, const Entity &e)
{
    lua_createtable(L, 2, 0);
    lua_pushnumber(L, e.id); lua_setfield(L, -2, "id");
    lua_pushnumber(L, e.generation); lua_setfield(L, -2, "generation");
}

int sceneDestroyEntity(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    s->scene.destroyEntity(e);
    return 0;
}

int sceneIsValid(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    lua_pushboolean(L, s->scene.isValid(e));
    return 1;
}

int sceneSetPosition(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    Vec3 p = readVec3(L, 3);
    s->scene.getTransform(e).setPosition(p);
    return 0;
}

int sceneGetPosition(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    pushVec3(L, s->scene.getTransform(e).getPosition());
    return 1;
}

int sceneSetScale(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    Vec3 sc = readVec3(L, 3);
    s->scene.getTransform(e).setScale(sc);
    return 0;
}

int sceneSetRotationEuler(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    float x = (float)luaL_checknumber(L, 3);
    float y = (float)luaL_checknumber(L, 4);
    float z = (float)luaL_checknumber(L, 5);
    s->scene.getTransform(e).setRotationEuler(x, y, z);
    return 0;
}

int sceneSetParent(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    Entity parent = readEntity(L, 3);
    s->scene.setParent(e, parent);
    return 0;
}

int sceneUpdate(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    s->scene.update();
    return 0;
}

int sceneGetWorldPosition(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    pushVec3(L, s->scene.getTransform(e).getWorldMatrix().getTranslation());
    return 1;
}

int sceneGetEntityCount(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    lua_pushnumber(L, (lua_Number)s->scene.getEntityCount());
    return 1;
}

int sceneClone(lua_State *L)
{
    SceneUserdata *s = checkScene(L, 1);
    Entity e = readEntity(L, 2);
    Entity c = s->scene.cloneEntity(e, true);
    pushEntity(L, c);
    return 1;
}

int sceneNew(lua_State *L)
{
    SceneUserdata *s = (SceneUserdata *)lua_newuserdata(L, sizeof(SceneUserdata));
    new (s) SceneUserdata(); // placement new (Scene has non-trivial ctor)
    luaL_getmetatable(L, "love3d.scene");
    lua_setmetatable(L, -2);
    return 1;
}

// ---- World / RigidBody userdata ------------------------------------------
struct WorldUserdata
{
    World world;
};

struct BodyUserdata
{
    RigidBody body;
};

WorldUserdata *checkWorld(lua_State *L, int idx)
{
    return static_cast<WorldUserdata *>(luaL_checkudata(L, idx, "love3d.world"));
}

BodyUserdata *checkBody(lua_State *L, int idx)
{
    return static_cast<BodyUserdata *>(luaL_checkudata(L, idx, "love3d.body"));
}

int worldNew(lua_State *L)
{
    WorldUserdata *w = (WorldUserdata *)lua_newuserdata(L, sizeof(WorldUserdata));
    new (w) WorldUserdata();
    luaL_getmetatable(L, "love3d.world");
    lua_setmetatable(L, -2);
    return 1;
}

int bodyNew(lua_State *L)
{
    BodyUserdata *b = (BodyUserdata *)lua_newuserdata(L, sizeof(BodyUserdata));
    new (b) BodyUserdata();
    int shapeType = (int)luaL_checknumber(L, 1);
    b->body.shape.type = (ShapeType)shapeType;
    if (lua_gettop(L) >= 4)
    {
        Vec3 half = readVec3(L, 2);
        b->body.shape.boxHalf = half;
    }
    if (lua_gettop(L) >= 2 && shapeType == 1) // sphere
    {
        b->body.shape.radius = (float)luaL_checknumber(L, 2);
    }
    b->body.setMass(1.0f);
    luaL_getmetatable(L, "love3d.body");
    lua_setmetatable(L, -2);
    return 1;
}

int worldAddBody(lua_State *L)
{
    WorldUserdata *w = checkWorld(L, 1);
    BodyUserdata *b = checkBody(L, 2);
    w->world.addBody(&b->body);
    return 0;
}

int worldStep(lua_State *L)
{
    WorldUserdata *w = checkWorld(L, 1);
    float dt = (float)luaL_checknumber(L, 2);
    Vec3 g(0, -9.81f, 0);
    if (lua_gettop(L) >= 4)
        g = readVec3(L, 3);
    w->world.step(dt, g);
    return 0;
}

int bodySetPosition(lua_State *L)
{
    BodyUserdata *b = checkBody(L, 1);
    b->body.position = readVec3(L, 2);
    return 0;
}

int bodyGetPosition(lua_State *L)
{
    BodyUserdata *b = checkBody(L, 1);
    pushVec3(L, b->body.position);
    return 1;
}

int bodySetMass(lua_State *L)
{
    BodyUserdata *b = checkBody(L, 1);
    b->body.setMass((float)luaL_checknumber(L, 2));
    return 0;
}

int bodySetStatic(lua_State *L)
{
    BodyUserdata *b = checkBody(L, 1);
    b->body.isStatic = lua_toboolean(L, 2) != 0;
    b->body.setMass(b->body.mass);
    return 0;
}

// ---- glTF ---------------------------------------------------------------
int sceneGc(lua_State *L); // forward declaration
extern const luaL_Reg sceneMethods[]; // forward declaration

int gltfLoadGLB(lua_State *L)
{
    // Expect a table of byte values (or a string).
    std::vector<uint8_t> data;
    if (lua_isstring(L, 1))
    {
        size_t len = 0;
        const char *s = lua_tolstring(L, 1, &len);
        data.assign((uint8_t *)s, (uint8_t *)s + len);
    }
    else if (lua_istable(L, 1))
    {
        lua_pushvalue(L, 1);
        lua_pushnil(L);
        while (lua_next(L, -2) != 0)
        {
            data.push_back((uint8_t)luaL_checknumber(L, -1));
            lua_pop(L, 1); // value, keep key
        }
        lua_pop(L, 1);
    }
    else
    {
        return luaL_error(L, "loadGLB expects a string or table of bytes");
    }

    GLTFResult result;
    std::string error;
    if (!GLTFLoader::loadGLB(data, result, error))
        return luaL_error(L, "glTF load failed: %s", error.c_str());

    // Pop the input argument so the stack starts clean.
    lua_pop(L, 1);

    // Build a new scene userdata.
    SceneUserdata *s = (SceneUserdata *)lua_newuserdata(L, sizeof(SceneUserdata));
    new (s) SceneUserdata();
    GLTFLoader::buildScene(s->scene, result);

    // Ensure the scene metatable exists (it should already be registered by
    // luaopen_love3d, but create it on demand as a fallback).
    luaL_getmetatable(L, "love3d.scene");
    if (!lua_istable(L, -1))
    {
        lua_pop(L, 1); // pop nil
        luaL_newmetatable(L, "love3d.scene");
        setFuncs(L, sceneMethods);
        lua_pushcfunction(L, sceneGc);
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }
    lua_setmetatable(L, -2);

    // Return a result table with the scene userdata and counts.
    lua_createtable(L, 0, 3);
    lua_pushnumber(L, result.meshes.size()); lua_setfield(L, -2, "meshCount");
    lua_pushnumber(L, result.nodeLocalMatrices.size()); lua_setfield(L, -2, "nodeCount");
    lua_pushvalue(L, -2); // push the scene userdata (2nd from top)
    lua_setfield(L, -2, "scene");
    return 1;
}

// ---- math helpers -------------------------------------------------------
int mathVec3(lua_State *L)
{
    double x = luaL_checknumber(L, 1);
    double y = luaL_checknumber(L, 2);
    double z = luaL_checknumber(L, 3);
    pushVec3(L, Vec3((float)x, (float)y, (float)z));
    return 1;
}

int mathDot(lua_State *L)
{
    Vec3 a = readVec3(L, 1);
    Vec3 b = readVec3(L, 2);
    lua_pushnumber(L, a.dot(b));
    return 1;
}

int mathCross(lua_State *L)
{
    Vec3 a = readVec3(L, 1);
    Vec3 b = readVec3(L, 2);
    pushVec3(L, a.cross(b));
    return 1;
}

int mathLength(lua_State *L)
{
    Vec3 a = readVec3(L, 1);
    lua_pushnumber(L, a.length());
    return 1;
}

int mathNormalize(lua_State *L)
{
    Vec3 a = readVec3(L, 1);
    pushVec3(L, a.normalized());
    return 1;
}

int mathMatTranslation(lua_State *L)
{
    Vec3 p = readVec3(L, 1);
    pushMat4(L, Mat4::translation(p));
    return 1;
}

int mathMatScaling(lua_State *L)
{
    Vec3 s = readVec3(L, 1);
    pushMat4(L, Mat4::scaling(s));
    return 1;
}

int mathMatRotationEuler(lua_State *L)
{
    float x = (float)luaL_checknumber(L, 1);
    float y = (float)luaL_checknumber(L, 2);
    float z = (float)luaL_checknumber(L, 3);
    pushMat4(L, Mat4::rotationEuler(x, y, z));
    return 1;
}

int mathMatPerspective(lua_State *L)
{
    float fov = (float)luaL_checknumber(L, 1);
    float aspect = (float)luaL_checknumber(L, 2);
    float near = (float)luaL_checknumber(L, 3);
    float far = (float)luaL_checknumber(L, 4);
    pushMat4(L, Mat4::perspective(fov, aspect, near, far));
    return 1;
}

int mathMatLookAt(lua_State *L)
{
    Vec3 eye = readVec3(L, 1);
    Vec3 center = readVec3(L, 2);
    Vec3 up = readVec3(L, 3);
    pushMat4(L, Mat4::lookAt(eye, center, up));
    return 1;
}

int mathMatMultiply(lua_State *L)
{
    // Read two 16-element tables.
    auto readMat = [](lua_State *L, int idx) -> Mat4 {
        Mat4 m;
        luaL_checktype(L, idx, LUA_TTABLE);
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
            {
                lua_rawgeti(L, idx, c * 4 + r + 1);
                m.at(c, r) = (float)luaL_checknumber(L, -1);
                lua_pop(L, 1);
            }
        return m;
    };
    Mat4 A = readMat(L, 1);
    Mat4 B = readMat(L, 2);
    pushMat4(L, A * B);
    return 1;
}

int mathVec3Transform(lua_State *L)
{
    Vec3 v = readVec3(L, 1);
    // read mat4 at index 2
    Mat4 m;
    luaL_checktype(L, 2, LUA_TTABLE);
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
        {
            lua_rawgeti(L, 2, c * 4 + r + 1);
            m.at(c, r) = (float)luaL_checknumber(L, -1);
            lua_pop(L, 1);
        }
    pushVec3(L, v.transform(m));
    return 1;
}

// ---- capabilities -------------------------------------------------------
int detectCaps(lua_State *L)
{
    const char *ver = luaL_checkstring(L, 1);
    std::vector<std::string> ext;
    if (lua_istable(L, 2))
    {
        lua_pushvalue(L, 2);
        lua_pushnil(L);
        while (lua_next(L, -2) != 0)
        {
            ext.push_back(luaL_checkstring(L, -1));
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    Capabilities c = detectCapabilities(ver, ext);
    lua_createtable(L, 0, 12);
    lua_pushboolean(L, c.gles3); lua_setfield(L, -2, "gles3");
    lua_pushboolean(L, c.supportsPBR); lua_setfield(L, -2, "supportsPBR");
    lua_pushboolean(L, c.supportsInstancing); lua_setfield(L, -2, "supportsInstancing");
    lua_pushboolean(L, c.supportsVAO); lua_setfield(L, -2, "supportsVAO");
    lua_pushboolean(L, c.supportsShadowMaps); lua_setfield(L, -2, "supportsShadowMaps");
    lua_pushnumber(L, c.glVersionMajor); lua_setfield(L, -2, "major");
    lua_pushnumber(L, c.glVersionMinor); lua_setfield(L, -2, "minor");
    lua_pushnumber(L, c.maxTextureSize); lua_setfield(L, -2, "maxTextureSize");
    lua_pushstring(L, c.summary().c_str()); lua_setfield(L, -2, "summary");
    return 1;
}


// ---- Lights --------------------------------------------------------------
int lightNew(lua_State *L)
{
    int type = (int)luaL_checknumber(L, 1);
    Light l;
    l.type = (LightType)type;
    if (lua_gettop(L) >= 4)
        l.position = readVec3(L, 2);
    if (lua_gettop(L) >= 5)
        l.color = readVec3(L, 3);
    l.intensity = (float)luaL_checknumber(L, lua_gettop(L));
    pushVec3(L, l.evaluate(Vec3(0, 0, 0), Vec3(0, 1, 0)));
    return 1;
}

int lightSystemEvaluate(lua_State *L)
{
    LightSystem sys;
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushvalue(L, 1);
    lua_pushnil(L);
    while (lua_next(L, -2) != 0)
    {
        luaL_checktype(L, -1, LUA_TTABLE);
        Light l;
        lua_rawgeti(L, -1, 1); l.type = (LightType)(int)luaL_checknumber(L, -1); lua_pop(L, 1);
        lua_rawgeti(L, -1, 2); l.position = readVec3(L, -1); lua_pop(L, 1);
        lua_rawgeti(L, -1, 3); l.color = readVec3(L, -1); lua_pop(L, 1);
        lua_rawgeti(L, -1, 4); l.intensity = (float)luaL_checknumber(L, -1); lua_pop(L, 1);
        sys.add(l);
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    Vec3 p = readVec3(L, 2);
    Vec3 n = readVec3(L, 3);
    pushVec3(L, sys.evaluate(p, n));
    return 1;
}

// ---- Terrain -------------------------------------------------------------
struct TerrainUserdata
{
    Terrain terrain;
};

TerrainUserdata *checkTerrain(lua_State *L, int idx)
{
    return static_cast<TerrainUserdata *>(luaL_checkudata(L, idx, "love3d.terrain"));
}

int terrainNew(lua_State *L)
{
    TerrainUserdata *t = (TerrainUserdata *)lua_newuserdata(L, sizeof(TerrainUserdata));
    new (t) TerrainUserdata();
    TerrainSettings s;
    if (lua_gettop(L) >= 1 && lua_istable(L, 1))
    {
        lua_getfield(L, 1, "width"); s.width = (int)luaL_checknumber(L, -1); lua_pop(L, 1);
        lua_getfield(L, 1, "size"); s.size = (float)luaL_checknumber(L, -1); lua_pop(L, 1);
        lua_getfield(L, 1, "maxHeight"); s.maxHeight = (float)luaL_checknumber(L, -1); lua_pop(L, 1);
        lua_getfield(L, 1, "octaves"); s.octaves = (int)luaL_checknumber(L, -1); lua_pop(L, 1);
    }
    t->terrain.setSettings(s);
    t->terrain.generate();
    luaL_getmetatable(L, "love3d.terrain");
    lua_setmetatable(L, -2);
    return 1;
}

int terrainHeightAt(lua_State *L)
{
    TerrainUserdata *t = checkTerrain(L, 1);
    float x = (float)luaL_checknumber(L, 2);
    float z = (float)luaL_checknumber(L, 3);
    lua_pushnumber(L, t->terrain.heightAt(x, z));
    return 1;
}

int terrainNormalAt(lua_State *L)
{
    TerrainUserdata *t = checkTerrain(L, 1);
    float x = (float)luaL_checknumber(L, 2);
    float z = (float)luaL_checknumber(L, 3);
    pushVec3(L, t->terrain.normalAt(x, z));
    return 1;
}

const luaL_Reg terrainMethods[] = {
    {"heightAt", terrainHeightAt},
    {"normalAt", terrainNormalAt},
    {nullptr, nullptr}
};

// ---- Sky -----------------------------------------------------------------
int skyNew(lua_State *L)
{
    Sky sky;
    if (lua_gettop(L) >= 1 && lua_istable(L, 1))
    {
        lua_getfield(L, 1, "zenith"); sky.zenith = readVec3(L, -1); lua_pop(L, 1);
        lua_getfield(L, 1, "horizon"); sky.horizon = readVec3(L, -1); lua_pop(L, 1);
    }
    pushVec3(L, sky.sample(Vec3(0, 1, 0)));
    return 1;
}

int skySample(lua_State *L)
{
    Sky sky;
    Vec3 d = readVec3(L, 1);
    pushVec3(L, sky.sample(d));
    return 1;
}

// ---- Water ---------------------------------------------------------------
int waterHeightAt(lua_State *L)
{
    Water w;
    w.update((float)luaL_checknumber(L, 1));
    float x = (float)luaL_checknumber(L, 2);
    float z = (float)luaL_checknumber(L, 3);
    lua_pushnumber(L, w.heightAt(x, z));
    return 1;
}

// ---- Particles -----------------------------------------------------------
struct ParticleSystemUserdata
{
    ParticleSystem ps;
};

ParticleSystemUserdata *checkParticles(lua_State *L, int idx)
{
    return static_cast<ParticleSystemUserdata *>(luaL_checkudata(L, idx, "love3d.particles"));
}

int particlesNew(lua_State *L)
{
    ParticleSystemUserdata *p = (ParticleSystemUserdata *)lua_newuserdata(L, sizeof(ParticleSystemUserdata));
    new (p) ParticleSystemUserdata();
    if (lua_gettop(L) >= 1)
        p->ps.setMaxParticles((size_t)luaL_checknumber(L, 1));
    luaL_getmetatable(L, "love3d.particles");
    lua_setmetatable(L, -2);
    return 1;
}

int particlesSpawn(lua_State *L)
{
    ParticleSystemUserdata *p = checkParticles(L, 1);
    Emitter e;
    e.position = readVec3(L, 2);
    e.lifetime = (float)luaL_checknumber(L, 3);
    p->ps.addEmitter(e);
    size_t idx = p->ps.spawn(e);
    lua_pushnumber(L, (lua_Number)idx);
    return 1;
}

int particlesUpdate(lua_State *L)
{
    ParticleSystemUserdata *p = checkParticles(L, 1);
    p->ps.update((float)luaL_checknumber(L, 2));
    lua_pushnumber(L, (lua_Number)p->ps.aliveCount());
    return 1;
}

int particlesCount(lua_State *L)
{
    ParticleSystemUserdata *p = checkParticles(L, 1);
    lua_pushnumber(L, (lua_Number)p->ps.getParticleCount());
    return 1;
}

const luaL_Reg particleMethods[] = {
    {"spawn", particlesSpawn},
    {"update", particlesUpdate},
    {"count", particlesCount},
    {nullptr, nullptr}
};

// ---- Assets --------------------------------------------------------------
struct AssetManagerUserdata
{
    AssetManager mgr;
};

AssetManagerUserdata *checkAssets(lua_State *L, int idx)
{
    return static_cast<AssetManagerUserdata *>(luaL_checkudata(L, idx, "love3d.assets"));
}

int assetsNew(lua_State *L)
{
    AssetManagerUserdata *a = (AssetManagerUserdata *)lua_newuserdata(L, sizeof(AssetManagerUserdata));
    new (a) AssetManagerUserdata();
    luaL_getmetatable(L, "love3d.assets");
    lua_setmetatable(L, -2);
    return 1;
}

int assetsRegister(lua_State *L)
{
    AssetManagerUserdata *a = checkAssets(L, 1);
    const char *path = luaL_checkstring(L, 2);
    int type = (int)luaL_checknumber(L, 3);
    a->mgr.registerAsset(path, (AssetType)type);
    return 0;
}

int assetsAcquire(lua_State *L)
{
    AssetManagerUserdata *a = checkAssets(L, 1);
    const char *path = luaL_checkstring(L, 2);
    AssetHandle h = a->mgr.acquire(path);
    lua_createtable(L, 0, 3);
    lua_pushboolean(L, h.valid()); lua_setfield(L, -2, "valid");
    lua_pushnumber(L, (lua_Number)h.getAsset()->refCount); lua_setfield(L, -2, "refCount");
    lua_pushnumber(L, (lua_Number)h.state()); lua_setfield(L, -2, "state");
    return 1;
}

int assetsLoad(lua_State *L)
{
    AssetManagerUserdata *a = checkAssets(L, 1);
    const char *path = luaL_checkstring(L, 2);
    lua_pushboolean(L, a->mgr.load(path));
    return 1;
}

int assetsCount(lua_State *L)
{
    AssetManagerUserdata *a = checkAssets(L, 1);
    lua_pushnumber(L, (lua_Number)a->mgr.count());
    return 1;
}

const luaL_Reg assetMethods[] = {
    {"register", assetsRegister},
    {"acquire", assetsAcquire},
    {"load", assetsLoad},
    {"count", assetsCount},
    {nullptr, nullptr}
};

// ---- Input ---------------------------------------------------------------
struct InputUserdata
{
    InputManager input;
};

InputUserdata *checkInput(lua_State *L, int idx)
{
    return static_cast<InputUserdata *>(luaL_checkudata(L, idx, "love3d.input"));
}

int inputNew(lua_State *L)
{
    InputUserdata *i = (InputUserdata *)lua_newuserdata(L, sizeof(InputUserdata));
    new (i) InputUserdata();
    luaL_getmetatable(L, "love3d.input");
    lua_setmetatable(L, -2);
    return 1;
}

int inputPress(lua_State *L)
{
    InputUserdata *i = checkInput(L, 1);
    i->input.pressButton((Button)(int)luaL_checknumber(L, 2));
    return 0;
}

int inputAxis(lua_State *L)
{
    InputUserdata *i = checkInput(L, 1);
    i->input.setAxis((InputAxis)(int)luaL_checknumber(L, 2), (float)luaL_checknumber(L, 3));
    return 0;
}

int inputHeld(lua_State *L)
{
    InputUserdata *i = checkInput(L, 1);
    lua_pushboolean(L, i->input.isButtonHeld((Button)(int)luaL_checknumber(L, 2)));
    return 1;
}

const luaL_Reg inputMethods[] = {
    {"press", inputPress},
    {"axis", inputAxis},
    {"held", inputHeld},
    {nullptr, nullptr}
};

// ---- AI ------------------------------------------------------------------
int aiAgentMove(lua_State *L)
{
    AIAgent agent;
    agent.position = readVec3(L, 1);
    agent.target = readVec3(L, 2);
    agent.maxSpeed = (float)luaL_checknumber(L, 3);
    agent.maxForce = (float)luaL_checknumber(L, 4);
    agent.update((float)luaL_checknumber(L, 5));
    pushVec3(L, agent.position);
    return 1;
}

int aiPatrolNext(lua_State *L)
{
    Patrol patrol;
    luaL_checktype(L, 1, LUA_TTABLE);
    lua_pushvalue(L, 1);
    lua_pushnil(L);
    while (lua_next(L, -2) != 0)
    {
        patrol.addPoint(readVec3(L, -1));
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    patrol.advance();
    pushVec3(L, patrol.getCurrentTarget());
    return 1;
}

// ---- module registration ------------------------------------------------
const luaL_Reg sceneMethods[] = {
    {"createEntity", sceneCreateEntity},
    {"destroyEntity", sceneDestroyEntity},
    {"isValid", sceneIsValid},
    {"setPosition", sceneSetPosition},
    {"getPosition", sceneGetPosition},
    {"setScale", sceneSetScale},
    {"setRotationEuler", sceneSetRotationEuler},
    {"setParent", sceneSetParent},
    {"update", sceneUpdate},
    {"getWorldPosition", sceneGetWorldPosition},
    {"getEntityCount", sceneGetEntityCount},
    {"clone", sceneClone},
    {nullptr, nullptr}
};

const luaL_Reg worldMethods[] = {
    {"addBody", worldAddBody},
    {"step", worldStep},
    {nullptr, nullptr}
};

const luaL_Reg bodyMethods[] = {
    {"setPosition", bodySetPosition},
    {"getPosition", bodyGetPosition},
    {"setMass", bodySetMass},
    {"setStatic", bodySetStatic},
    {nullptr, nullptr}
};

void registerMath(lua_State *L)
{
    lua_createtable(L, 0, 12);
    const luaL_Reg f[] = {
        {"vec3", mathVec3},
        {"dot", mathDot},
        {"cross", mathCross},
        {"length", mathLength},
        {"normalize", mathNormalize},
        {"matTranslation", mathMatTranslation},
        {"matScaling", mathMatScaling},
        {"matRotationEuler", mathMatRotationEuler},
        {"matPerspective", mathMatPerspective},
        {"matLookAt", mathMatLookAt},
        {"matMultiply", mathMatMultiply},
        {"vec3Transform", mathVec3Transform},
        {nullptr, nullptr}
    };
    setFuncs(L, f);
    lua_setfield(L, -2, "math");
}

int sceneGc(lua_State *L)
{
    SceneUserdata *s = static_cast<SceneUserdata *>(lua_touserdata(L, 1));
    if (s) s->~SceneUserdata();
    return 0;
}

} // namespace

int luaopen_love3d(lua_State *L)
{
    lua_createtable(L, 0, 8);

    lua_pushstring(L, "0.1.0"); lua_setfield(L, -2, "VERSION");

    registerMath(L);

    // capabilities
    {
        lua_createtable(L, 0, 1);
        lua_pushcfunction(L, detectCaps); lua_setfield(L, -2, "detect");
        lua_setfield(L, -2, "capabilities");
    }

    // gltf
    {
        lua_createtable(L, 0, 1);
        lua_pushcfunction(L, gltfLoadGLB); lua_setfield(L, -2, "loadGLB");
        lua_setfield(L, -2, "gltf");
    }


    // lights
    {
        lua_createtable(L, 0, 2);
        lua_pushcfunction(L, lightNew); lua_setfield(L, -2, "new");
        lua_pushcfunction(L, lightSystemEvaluate); lua_setfield(L, -2, "evaluate");
        lua_setfield(L, -2, "lights");
    }

    // sky
    {
        lua_createtable(L, 0, 2);
        lua_pushcfunction(L, skyNew); lua_setfield(L, -2, "new");
        lua_pushcfunction(L, skySample); lua_setfield(L, -2, "sample");
        lua_setfield(L, -2, "sky");
    }

    // water
    {
        lua_createtable(L, 0, 1);
        lua_pushcfunction(L, waterHeightAt); lua_setfield(L, -2, "heightAt");
        lua_setfield(L, -2, "water");
    }

    // terrain metatable
    {
        luaL_newmetatable(L, "love3d.terrain");
        setFuncs(L, terrainMethods);
        lua_pushcfunction(L, [](lua_State *L) -> int {
            TerrainUserdata *t = static_cast<TerrainUserdata *>(lua_touserdata(L, 1));
            if (t) t->~TerrainUserdata();
            return 0;
        });
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }

    // particles metatable
    {
        luaL_newmetatable(L, "love3d.particles");
        setFuncs(L, particleMethods);
        lua_pushcfunction(L, [](lua_State *L) -> int {
            ParticleSystemUserdata *p = static_cast<ParticleSystemUserdata *>(lua_touserdata(L, 1));
            if (p) p->~ParticleSystemUserdata();
            return 0;
        });
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }

    // assets metatable
    {
        luaL_newmetatable(L, "love3d.assets");
        setFuncs(L, assetMethods);
        lua_pushcfunction(L, [](lua_State *L) -> int {
            AssetManagerUserdata *a = static_cast<AssetManagerUserdata *>(lua_touserdata(L, 1));
            if (a) a->~AssetManagerUserdata();
            return 0;
        });
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }

    // input metatable
    {
        luaL_newmetatable(L, "love3d.input");
        setFuncs(L, inputMethods);
        lua_pushcfunction(L, [](lua_State *L) -> int {
            InputUserdata *i = static_cast<InputUserdata *>(lua_touserdata(L, 1));
            if (i) i->~InputUserdata();
            return 0;
        });
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }

    // Pop all metatable tables so the module table (index 1) is back on top
    // before setting the sub-table fields (lights/sky/water/ai) and the
    // constructor functions. Without this they would be set on the wrong table.
    lua_settop(L, 1);

    // ai
    {
        lua_createtable(L, 0, 2);
        lua_pushcfunction(L, aiAgentMove); lua_setfield(L, -2, "agentMove");
        lua_pushcfunction(L, aiPatrolNext); lua_setfield(L, -2, "patrolNext");
        lua_setfield(L, -2, "ai");
    }

    // scene metatable
    {
        luaL_newmetatable(L, "love3d.scene");
        setFuncs(L, sceneMethods);
        lua_pushcfunction(L, sceneGc);
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }

    // world metatable
    {
        luaL_newmetatable(L, "love3d.world");
        setFuncs(L, worldMethods);
        lua_pushcfunction(L, [](lua_State *L) -> int {
            WorldUserdata *w = static_cast<WorldUserdata *>(lua_touserdata(L, 1));
            if (w) w->~WorldUserdata();
            return 0;
        });
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }

    // body metatable
    {
        luaL_newmetatable(L, "love3d.body");
        setFuncs(L, bodyMethods);
        lua_pushcfunction(L, [](lua_State *L) -> int {
            BodyUserdata *b = static_cast<BodyUserdata *>(lua_touserdata(L, 1));
            if (b) b->~BodyUserdata();
            return 0;
        });
        lua_setfield(L, -2, "__gc");
        lua_pushvalue(L, -1);
        lua_setfield(L, -2, "__index");
    }

    // The scene/world/body metatable blocks above left their tables on the
    // stack. Pop them so the constructor fields are set on the module table.
    lua_settop(L, 1);

    lua_pushcfunction(L, sceneNew); lua_setfield(L, -2, "newScene");
    lua_pushcfunction(L, worldNew); lua_setfield(L, -2, "newWorld");
    lua_pushcfunction(L, bodyNew); lua_setfield(L, -2, "newBody");
    lua_pushcfunction(L, terrainNew); lua_setfield(L, -2, "newTerrain");
    lua_pushcfunction(L, particlesNew); lua_setfield(L, -2, "newParticles");
    lua_pushcfunction(L, assetsNew); lua_setfield(L, -2, "newAssets");
    lua_pushcfunction(L, inputNew); lua_setfield(L, -2, "newInput");

    return 1;
}

} // namespace love3d
