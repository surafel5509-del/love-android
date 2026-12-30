# Host unit tests for love3d_core.
cmake_minimum_required(VERSION 3.16)

set(LOVE3D_TEST_SOURCES
    test_math.cpp
    test_scene.cpp
    test_gltf.cpp
    test_physics.cpp
    test_capabilities.cpp
    test_render.cpp
    test_assets.cpp
    test_terrain.cpp
    test_anim.cpp
    test_systems.cpp
)

# A minimal Lua 5.1 interpreter is built from the vendored megasource source when
# available, so the Lua bindings can be exercised on the host too.
set(LOVE3D_LUA51_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../megasource/libs/lua-5.1.5/src")

set(LOVE3D_HAVE_LUA_TESTS OFF)
if(EXISTS "${LOVE3D_LUA51_DIR}/lua.c")
    list(APPEND LOVE3D_TEST_SOURCES test_lua.cpp)
    # Compile the Lua 5.1 C sources directly into the test runner so the Lua
    # symbols are always available at link time (a separate static archive
    # can be left unresolved due to link-order/archive-extraction rules).
    # Exclude lua.c and luac.c: they are standalone interpreters with their own
    # main() and are not needed — the library API (luaL_newstate etc.) lives in
    # lapi.c / lauxlib.c / lbaselib.c etc.
    file(GLOB LOVE3D_LUA51_SRCS
        "${LOVE3D_LUA51_DIR}/*.c"
    )
    list(REMOVE_ITEM LOVE3D_LUA51_SRCS
        "${LOVE3D_LUA51_DIR}/lua.c"
        "${LOVE3D_LUA51_DIR}/luac.c"
    )
    set(LOVE3D_HAVE_LUA_TESTS ON)
endif()

# Compile test sources directly into the runner so the static test registrars are
# not dropped by the linker.
add_executable(love3d_test_runner
    love3d_test_runner.cpp
    ${LOVE3D_TEST_SOURCES}
    ${LOVE3D_LUA51_SRCS}
)
target_include_directories(love3d_test_runner PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
if(LOVE3D_HAVE_LUA_TESTS)
    target_include_directories(love3d_test_runner PRIVATE "${LOVE3D_LUA51_DIR}")
endif()
target_link_libraries(love3d_test_runner PRIVATE love3d_core)

add_test(NAME love3d_tests COMMAND love3d_test_runner)
