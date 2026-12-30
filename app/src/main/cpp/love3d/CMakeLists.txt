# LOVE3D — Android-first 3D engine module for the LÖVE-Android project.
#
# Builds two things:
#   * liblove3d  — the engine shared library used on Android (links GLES/EGL + Lua).
#   * love3d_core — a platform-independent static core (math/scene/gltf/physics/
#                   render-data/capabilities/lua-bindings) that can be built and
#                   unit-tested on a host without a GPU.
#
# The GPU-dependent render backend (RenderDevice, GLES shaders) is only compiled
# when LOVE3D_HAVE_GLES is ON (set automatically on Android / when EGL is found).
#
# Zlib license (matches the LÖVE project). Original work for LOVE-Android.

cmake_minimum_required(VERSION 3.16)

project(love3d LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(LOVE3D_BUILD_TESTS "Build love3d host unit tests" OFF)
option(LOVE3D_HAVE_GLES "Compile the OpenGL ES render backend" OFF)

# ---- Determine if we are building for Android ------------------------------
if(ANDROID)
    set(LOVE3D_HAVE_GLES ON)
endif()

# ---- Detect Lua (for the Lua bindings) -------------------------------------
# On Android, LuaJIT headers/symbols come from the LÖVE build; the parent
# project sets LOVE3D_LUA_INCLUDE_DIR / LOVE3D_LUA_TARGET before adding this
# subdirectory. On the host we fall back to the vendored Lua 5.1 source in
# megasource (used for unit tests only).
set(LOVE3D_HAVE_LUA OFF)
if(LOVE3D_LUA_INCLUDE_DIR)
    set(LOVE3D_HAVE_LUA ON)
elseif(ANDROID)
    # Android: use LuaJIT headers from megasource.
    set(LOVE3D_LUA_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../megasource/libs/LuaJIT/src")
    set(LOVE3D_HAVE_LUA ON)
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../megasource/libs/lua-5.1.5/src/lua.h")
    set(LOVE3D_LUA_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../megasource/libs/lua-5.1.5/src")
    set(LOVE3D_HAVE_LUA ON)
else()
    find_path(LOVE3D_LUA_INCLUDE_DIR lua.h)
    if(LOVE3D_LUA_INCLUDE_DIR)
        set(LOVE3D_HAVE_LUA ON)
    endif()
endif()

# ---- Collect core sources (no GPU dependency) ------------------------------
file(GLOB LOVE3D_CORE_SRC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/math/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/scene/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/gltf/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/physics3d/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/render/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/device/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/asset/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/anim/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/terrain/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/input/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/audio/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ai/*.cpp"
)

if(LOVE3D_HAVE_LUA)
    file(GLOB LOVE3D_LUA_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/lua/*.cpp")
    list(APPEND LOVE3D_CORE_SRC ${LOVE3D_LUA_SRC})
endif()

add_library(love3d_core STATIC ${LOVE3D_CORE_SRC})
target_include_directories(love3d_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
if(LOVE3D_HAVE_LUA)
    target_include_directories(love3d_core PUBLIC "${LOVE3D_LUA_INCLUDE_DIR}")
endif()

# ---- GPU backend (Android only) -------------------------------------------
if(LOVE3D_HAVE_GLES)
    file(GLOB LOVE3D_GLES_SRC
        "${CMAKE_CURRENT_SOURCE_DIR}/src/render/gles/*.cpp"
    )
    add_library(love3d SHARED ${LOVE3D_GLES_SRC})
    target_include_directories(love3d PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(love3d PRIVATE love3d_core)

    # OpenGL ES 3.0 + EGL are provided by the Android system / NDK.
    find_library(GLESV3_LIB GLESv3)
    find_library(EGL_LIB EGL)
    find_library(LOG_LIB log)
    find_library(ANDROID_LIB android)
    if(GLESV3_LIB)
        target_link_libraries(love3d PRIVATE ${GLESV3_LIB} ${EGL_LIB} ${LOG_LIB} ${ANDROID_LIB})
    endif()

    # Lua symbols come from the LÖVE/LuaJIT shared library on device.
    # The parent project sets LOVE3D_LUA_TARGET=luajit on Android.
    if(LOVE3D_LUA_TARGET)
        target_link_libraries(love3d PRIVATE ${LOVE3D_LUA_TARGET})
    endif()

    # On Android, Gradle's externalNativeBuild packages all CMake-built
    # shared libraries automatically — do not set a custom output directory.
    if(NOT ANDROID)
        set_target_properties(love3d PROPERTIES
            OUTPUT_NAME "love3d")
    endif()
endif()

# ---- Host tests ------------------------------------------------------------
if(LOVE3D_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
