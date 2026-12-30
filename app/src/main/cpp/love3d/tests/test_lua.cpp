#include "test_framework.h"

#include "love3d/lua/Lua.h"

extern "C" {
#include <lauxlib.h>
#include <lualib.h>
}

#include <cstdio>
#include <string>

namespace
{
// Run a Lua chunk; returns true if it executed without error.
bool runLua(lua_State *L, const std::string &code)
{
    if (luaL_dostring(L, code.c_str()) != 0)
    {
        std::string msg = lua_tostring(L, -1);
        lua_pop(L, 1);
        std::fprintf(stderr, "LUA ERROR: %s\n", msg.c_str());
        return false;
    }
    return true;
}

lua_State *newState()
{
    lua_State *L = luaL_newstate();
    luaL_openlibs(L);
    // luaopen_love3d returns the module table on the stack. Register it both as
    // a global and in package.loaded so require("love3d") resolves it.
    love3d::luaopen_love3d(L);
    lua_setglobal(L, "love3d");
    lua_getglobal(L, "love3d");
    lua_getglobal(L, "package");
    lua_getfield(L, -1, "loaded");
    lua_pushvalue(L, -3);
    lua_setfield(L, -2, "love3d");
    lua_settop(L, 0);
    return L;
}
} // namespace




TEST(lua_module_registers)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        assert(love3d.VERSION, "no VERSION")
        assert(type(love3d.newScene) == "function")
        assert(type(love3d.newWorld) == "function")
        assert(type(love3d.math.vec3) == "function")
    )"));
    lua_close(L);
}

TEST(lua_math_helpers)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local m = love3d.math
        local a = m.vec3(1, 2, 3)
        local b = m.vec3(4, 5, 6)
        assert(m.dot(a, b) == 32, "dot wrong")
        local c = m.cross(a, b)
        assert(math.abs(c[1] - (2*6 - 3*5)) < 1e-4, "cross wrong")
        assert(m.length(a) > 3.7 and m.length(a) < 3.8, "length wrong")
        local n = m.normalize(a)
        assert(math.abs(m.length(n) - 1) < 1e-4, "normalize wrong")
        local t = m.matTranslation(m.vec3(5, 0, 0))
        local p = m.vec3Transform(m.vec3(0,0,0), t)
        assert(math.abs(p[1] - 5) < 1e-4, "transform wrong")
        local proj = m.matPerspective(1.5707963, 1, 0.1, 100)
        assert(#proj == 16, "mat wrong size")
    )"));
    lua_close(L);
}

TEST(lua_capabilities)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local c = love3d.capabilities.detect("3.2", {})
        assert(c.gles3, "should detect gles3")
        assert(c.supportsPBR, "should support PBR")
        assert(c.major == 3 and c.minor == 2, "version wrong")
        local c2 = love3d.capabilities.detect("2.0", {"GL_OES_texture_float"})
        assert(not c2.gles3, "gles2 should not be gles3")
        assert(not c2.supportsPBR, "gles2 should not support PBR")
    )"));
    lua_close(L);
}

TEST(lua_scene_transform)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local scene = love3d.newScene()
        local parent = scene:createEntity()
        local child = scene:createEntity()
        scene:setPosition(parent, love3d.math.vec3(10, 0, 0))
        scene:setParent(child, parent)
        scene:update()
        local wp = scene:getWorldPosition(child)
        assert(math.abs(wp[1] - 10) < 1e-4, "world pos wrong: " .. tostring(wp[1]))
        assert(scene:getEntityCount() == 2, "entity count wrong")
        -- clone
        local dup = scene:clone(parent)
        assert(scene:isValid(dup), "clone invalid")
        assert(scene:getEntityCount() == 4, "clone count wrong: " .. tostring(scene:getEntityCount()))
    )"));
    lua_close(L);
}

TEST(lua_physics_world)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local world = love3d.newWorld()
        -- shape type 2 = BOX (ground). boxHalf = (10, 0.5, 10)
        local ground = love3d.newBody(2, love3d.math.vec3(10, 0.5, 10))
        ground:setStatic(true)
        ground:setPosition(love3d.math.vec3(0, -0.5, 0))
        world:addBody(ground)
        -- shape type 1 = SPHERE
        local ball = love3d.newBody(1, 0.5)
        ball:setPosition(love3d.math.vec3(0, 5, 0))
        world:addBody(ball)
        for i = 1, 100 do
            world:step(0.02, love3d.math.vec3(0, -10, 0))
        end
        local p = ball:getPosition()
        assert(p[2] < 5, "ball should fall")
        assert(p[2] > -1, "ball should settle on ground: " .. tostring(p[2]))
    )"));
    lua_close(L);
}

TEST(lua_gltf_load)
{
    // Build a tiny GLB in Lua (bytes as a table) and load it.
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        -- Minimal GLB: a triangle. Reuse a compact builder.
        local function u32(v)
            -- Lua 5.1 has no bitwise ops; use math.floor + string.char.
            local b0 = math.floor(v % 256)
            local b1 = math.floor((v / 256) % 256)
            local b2 = math.floor((v / 65536) % 256)
            local b3 = math.floor((v / 16777216) % 256)
            return string.char(b0, b1, b2, b3)
        end
        -- Lua 5.1 has no string.pack; hardcode little-endian float32 bytes.
        -- 0.0f = 00 00 00 00, 1.0f = 00 00 80 3F
        local zero = string.char(0, 0, 0, 0)
        local one = string.char(0, 0, 128, 63)
        local positions = zero .. zero .. zero .. one .. zero .. zero .. zero .. one .. zero
        local indices = u32(0) .. u32(1) .. u32(2)
        local bin = positions .. indices
        local json = [[{
            "asset":{"version":"2.0"}, "scene":0,
            "scenes":[{"nodes":[0]}], "nodes":[{"mesh":0}],
            "meshes":[{"primitives":[{"attributes":{"POSITION":0},"indices":1}]}],
            "buffers":[{"byteLength":]] .. tostring(#bin) .. [[}],
            "bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":36},{"buffer":0,"byteOffset":36,"byteLength":12}],
            "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":1,"componentType":5125,"count":3,"type":"SCALAR"}]
        }]]
        local jsonPadded = json .. string.rep(" ", (4 - #json % 4) % 4)
        local glb = "glTF" .. u32(2) .. u32(12 + 8 + #jsonPadded + 8 + #bin)
            .. u32(#jsonPadded) .. u32(0x4E4F534A) .. jsonPadded
            .. u32(#bin) .. u32(0x004E4942) .. bin
        local result = love3d.gltf.loadGLB(glb)
        assert(result.meshCount == 1, "meshCount wrong")
        assert(result.scene, "no scene built")
        assert(result.scene:getEntityCount() == 1, "scene entity count wrong")
    )"));
    lua_close(L);
}

TEST(lua_lights)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        -- directional light (type 0) above, intensity 2
        local light = love3d.lights.new(0, love3d.math.vec3(0,1,0), love3d.math.vec3(1,1,1), 2)
        assert(math.abs(light[2] - 2) < 1e-4, "light eval wrong: " .. tostring(light[2]))
        -- light system sums multiple lights
        local lights = {
            {0, love3d.math.vec3(0,1,0), love3d.math.vec3(1,1,1), 1},
            {0, love3d.math.vec3(0,1,0), love3d.math.vec3(1,1,1), 1},
        }
        local total = love3d.lights.evaluate(lights, love3d.math.vec3(0,0,0), love3d.math.vec3(0,1,0))
        assert(math.abs(total[2] - 2) < 1e-4, "light system sum wrong: " .. tostring(total[2]))
    )"));
    lua_close(L);
}

TEST(lua_terrain)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local t = love3d.newTerrain({width=8, size=20, maxHeight=5, octaves=3})
        local h = t:heightAt(0, 0)
        assert(h >= -5 and h <= 5, "terrain height out of range: " .. tostring(h))
        local n = t:normalAt(0, 0)
        assert(math.abs(n[2]) > 0.9, "terrain normal should point up")
    )"));
    lua_close(L);
}

TEST(lua_sky_water)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        -- sky samples produce a color
        local up = love3d.sky.sample(love3d.math.vec3(0,1,0))
        assert(#up == 3, "sky sample wrong size")
        local skyColor = love3d.sky.new({zenith=love3d.math.vec3(0.2,0.4,0.8), horizon=love3d.math.vec3(0.7,0.8,0.95)})
        assert(#skyColor == 3, "sky.new wrong")
        -- water height
        local wh = love3d.water.heightAt(0, 0, 0)
        assert(type(wh) == "number", "water height not number")
    )"));
    lua_close(L);
}

TEST(lua_particles)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local ps = love3d.newParticles(64)
        local idx = ps:spawn(love3d.math.vec3(0,0,0), 0.3)
        assert(type(idx) == "number", "spawn returned non-number")
        assert(ps:count() == 1, "particle count wrong: " .. tostring(ps:count()))
        -- advance past lifetime (0.3s) -> dead
        local alive2 = ps:update(0.5)
        assert(alive2 == 0, "should be dead: " .. tostring(alive2))
    )"));
    lua_close(L);
}

TEST(lua_assets)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local mgr = love3d.newAssets()
        mgr:register("cube.glb", 1)
        assert(mgr:count() == 1, "asset not registered")
        local h = mgr:acquire("cube.glb")
        assert(h.valid, "acquire should be valid")
        assert(h.refCount == 1, "refCount wrong: " .. tostring(h.refCount))
        -- no loader -> state should be FAILED (2)
        assert(h.state == 3, "state wrong: " .. tostring(h.state))
    )"));
    lua_close(L);
}

TEST(lua_input)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        local input = love3d.newInput()
        -- Button A = 4
        input:press(4)
        assert(input:held(4), "A should be held")
        input:axis(0, 0.5)
        input:axis(1, -0.3)
    )"));
    lua_close(L);
}

TEST(lua_ai)
{
    lua_State *L = newState();
    CHECK(runLua(L, R"(
        local love3d = require("love3d")
        -- agent moves toward target
        local pos = love3d.ai.agentMove(
            love3d.math.vec3(0,0,0),
            love3d.math.vec3(10,0,0),
            5, 20, 0.5)
        assert(pos[1] > 0, "agent did not move: " .. tostring(pos[1]))
        -- patrol cycles through points
        local pts = {love3d.math.vec3(0,0,0), love3d.math.vec3(5,0,0)}
        local next = love3d.ai.patrolNext(pts)
        assert(math.abs(next[1] - 5) < 1e-4, "patrol next wrong: " .. tostring(next[1]))
    )"));
    lua_close(L);
}
