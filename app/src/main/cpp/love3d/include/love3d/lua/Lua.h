// LOVE3D — Lua bindings entry point.
// Zlib license.
#pragma once

struct lua_State;

namespace love3d
{
// Registers the `love3d` Lua module (require("love3d")).
// Lua 5.1 / LuaJIT C API compatible.
int luaopen_love3d(lua_State *L);
} // namespace love3d
