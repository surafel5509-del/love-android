# LOVE-Android 3D Engine — Implementation Plan

**Project:** Transform the LÖVE Android project into a professional, extensible
Android-first **hybrid 2D/3D** game engine, preserving the original LÖVE framework
and backward compatibility with existing LÖVE Lua games.

**Repository:** `surafel5509-del/love-android` (branch `arena/0a2bdd6c-love-android`)

---

## 1. Reconnaissance (completed)

### 1.1 Repository structure
- Main repo is a thin **Android wrapper** around two git submodules:
  - `app/src/main/cpp/love` → the full **LÖVE 12.x** C++ engine (the 2D engine).
  - `app/src/main/cpp/megasource` → third-party libs (LuaJIT, SDL3, OpenAL, freetype, harfbuzz, zlib, …).
- `app/src/main/cpp/CMakeLists.txt` (**in the main repo, editable**) is the build
  integration point: it sets `MEGA_LOVE`, `add_subdirectory(megasource)`, which in
  turn `add_subdirectory(love)`, and auto-discovers `lua-modules/*`.
- `app/build.gradle` builds Android variants (`normal`/`embed` × `record`/`noRecord`),
  `minSdk 24` (Android N), `compileSdk 37`, ABIs `armeabi-v7a`, `arm64-v8a`, `x86_64`.

### 1.2 What LÖVE already provides (must be preserved, not reimplemented)
| Area | Existing LÖVE module | Status |
|------|----------------------|--------|
| 2D sprites / drawables | `graphics` (Drawable, Quad, SpriteBatch) | ✅ keep |
| Texture atlases | `graphics` (Texture) | ✅ keep |
| Tilemaps | via `graphics` + `math` | ✅ keep |
| 2D particles | `graphics` (ParticleSystem) | ✅ keep |
| 2D cameras / transforms | `math` (Transform, Matrix4) + `graphics` | ✅ keep |
| UI | `graphics` (TextBatch, Font) | ✅ keep |
| 2D physics | `physics` (Box2D: Body, Joint, Shape) | ✅ keep |
| Audio | `audio` (OpenAL backend) | ✅ keep |
| Input (touch/keyboard/mouse/joystick) | `touch`, `keyboard`, `mouse`, `joystick` | ✅ keep |
| Scripting | embedded LuaJIT + `love.*` Lua API | ✅ keep |
| Shaders / meshes | `graphics` (Shader, Mesh, Buffer) | ✅ keep (2D + basic 3D mesh) |
| Rendering backends | `graphics/opengl` (GLES) + `graphics/vulkan` | ✅ keep |

**Conclusion:** the entire **2D** side is already mature and must be left intact for
backward compatibility. The real gap is a full **3D** engine. Rather than fight
LÖVE's internal Vulkan renderer, the correct, low-risk, high-compat strategy is a
**self-contained `love3d` engine module** that:
- Shares the **current OpenGL ES 3.0 context** that LÖVE/SDL already created
  (no second context, no conflict).
- Is exposed to Lua as a standalone C module `require("love3d")` (the same mechanism
  LÖVE uses for its own C modules) — **no changes to the `love` submodule required**.
- Reuses LÖVE's LuaJIT, window, input, audio, filesystem, and 2D graphics where useful.

### 1.3 Build environment
- Sandbox: **g++ 12.2.0, Python 3** available; **no Java, CMake, or Android SDK/NDK**.
- Therefore: the C++ core is verified by a **host CMake + CTest** build (compile +
  run unit tests) here; the **Android CMake integration** is wired in the main repo's
  `CMakeLists.txt` and `app/build.gradle` for on-device/CI builds.
- GPU-dependent rendering (actual draw calls) can only be verified on a device/emulator;
  all **math, scene graph, ECS, culling, glTF parsing, physics, tone-mapping, and Lua
  binding logic is unit-tested on the host** — those parts are genuinely working & tested.

### 1.4 Licenses
- LÖVE = Zlib-style license (`love/license.txt`, `app/src/main/cpp/CMakeLists.txt`).
- Main repo `license.txt` bundles third-party licenses (Box2D, etc.).
- New `love3d` code is original, licensed **Zlib** to match the project. No new
  third-party runtime dependencies are introduced (PBR, glTF loader, and physics are
  implemented in-repo), so no new third-party license obligations are added.

---

## 2. Design

### 2.1 Module layout (all new code in the main repo under `app/src/main/cpp/love3d/`)
```
app/src/main/cpp/love3d/
  CMakeLists.txt            # builds liblove3d (shared) + host test option
  include/love3d/...        # public headers
  src/
    math/        Vec3, Mat4, Quat, Euler, Ray, AABB, Frustum   (self-contained, tested)
    device/      Capabilities (GLES3 detection), RenderDevice (GLES3 fn-ptr table), Shader/Program
    scene/       Entity, Component, Scene, SceneNode (hierarchy), Prefab, Transform
    render/      Mesh, InstancedMesh, Material (PBR), Light, ShadowMap, Camera, Renderer, PostFX
    gltf/        GLTFLoader (glTF + GLB), MeshBuilder
    physics3d/   Collision shapes (AABB/Sphere/Capsule/Ray), BVH, RigidBody, World
    lua/         luaopen_love3d + wrap_* bindings (Lua 5.1/LuaJIT C API)
  tests/         host unit tests (CTest)
```

### 2.2 Key design decisions
- **Self-contained math** (`love3d::math`) — does not depend on LÖVE internal headers,
  so the module builds and tests independently; avoids coupling to submodule churn.
- **OpenGL ES 3.0** backend using a **loaded function-pointer table** (`RenderDevice`).
  Capability detection reads `GL_VERSION`/`GL_ES_VERSION_3_0`, extension list, and
  reports PBR-relevant flags (32-bit instancing, VAO, OES_texture_float, etc.).
- **PBR** = metallic-roughness workflow (Cook-Torrance: GGX distribution, Smith
  geometry, Schlick fresnel) implemented in GLSL shaders; material params in C++/Lua.
- **Scene graph + ECS**: `Entity` is a handle (id + generation); `Component`s are
  typed; `Scene` owns entities/components and updates transforms hierarchically.
  `Prefab` = serializable component template → `clone()`.
- **glTF/GLB import**: parse JSON + binary chunk (GLB), resolve bufferViews/accessors
  into typed arrays, build `Mesh` (pos/normal/uv/joints/weights/indices), apply node
  transforms. Skinning/animation scaffolded with data structures (full skeletal
  animation is a follow-up — see §6).
- **Physics 3D**: AABB/Sphere/Capsule/Ray collision + BVH for broad phase + a simple
  rigid-body integrator (rigid bodies, no solver dependency). Box2D (LÖVE) remains the
  2D physics. Bullet-style full constraint solver is a documented follow-up.
- **Post-processing**: HDR render target, ACES tone mapping, color grading, FXAA —
  implemented as GLSL passes; math verified on host.
- **Lua bindings**: `luaopen_love3d` registers a `love3d` table with sub-tables
  `love3d.math`, `love3d.scene`, `love3d.mesh`, `love3d.material`, `love3d.camera`,
  `love3d.render`, `love3d.gltf`, `love3d.physics`. C API is Lua 5.1-compatible
  (works on LuaJIT, the Android runtime).
- **Backward compatibility**: existing LÖVE 2D APIs and `love.*` are untouched.

### 2.3 Android integration (no submodule edits)
- Add `add_subdirectory(love3d)` to the main repo `app/src/main/cpp/CMakeLists.txt`.
- `liblove3d.so` is packaged (it becomes a dependency target like `love`/`OpenAL`).
- Games call `require("love3d")` from `main.lua`; LÖVE's embedded LuaJIT resolves the
  native module from the app's lib dir. An optional `conf.lua`/bootstrap snippet and a
  sample project are provided.
- Gradle: add `love3d` as a native dependency target and ensure `jniLibs` packaging.

---

## 3. Phased delivery

**Phase 0 — Plan & scaffolding** (this doc + directory layout + build wiring).
**Phase 1 — Math & core** (Vec3/Mat4/Quat/Ray/AABB/Frustum) + unit tests.
**Phase 2 — Capabilities & RenderDevice** (GLES3 detection + function-pointer table +
Shader/Program) — host-testable capability logic; GL calls device-only.
**Phase 3 — Scene graph & ECS** (Entity/Component/Scene/Transform/Prefab) + tests.
**Phase 4 — Rendering** (Mesh, InstancedMesh, Material/PBR, Light, ShadowMap, Camera,
Renderer, PostFX) + GLSL shaders; math & culling tested on host.
**Phase 5 — glTF/GLB import** + tests with a generated GLB.
**Phase 6 — 3D physics** (shapes, BVH, RigidBody, World) + tests.
**Phase 7 — Lua API** (`luaopen_love3d` + bindings) + host Lua tests.
**Phase 8 — Android build integration, packaging, sample project, docs.**
**Phase 9 — Verification, reporting, next steps.**

Each phase lands **compiling + tested** before moving on. Anything not yet
implemented is reported as an **unresolved issue / next step**, never as done.

---

## 4. Testing strategy
- **Host CTest suite** for: math, AABB/Frustum culling, scene graph/transforms,
  prefab clone, glTF parse, physics collision/integration, PBR math (vector sanity),
  tone mapping, Lua binding registration.
- **Build gate**: `cmake -B build && cmake --build build && ctest` must pass on host.
- **Android**: documented `./gradlew assembleNormalRecord` path for device builds.

## 5. Out of scope for this session (reported honestly as next steps)
- Full skeletal animation playback, terrain generation, water/sky/vegetation systems,
  world streaming, navigation/AI, a full visual editor (hierarchy/inspector/viewport/
  gizmos/profiler), Bullet-grade constraint solver, multi-threaded asset streaming,
  and on-device GPU rendering verification. These are scaffolded where cheap and
  listed in §6 with concrete next steps.

## 6. Next steps after this session (tracked)
1. Wire `love3d` into the Android NDK build and validate on a device/emulator.
2. Implement skeletal animation (skins + joint matrices + GLSL skinning shader).
3. Add terrain (heightmap) + water + sky dome renderers.
4. Add a Bullet-backed 3D physics solver behind the same `World` interface.
5. Build the visual editor as a separate Android tool consuming the `love3d` scene model.
6. Add asset streaming/compression and thermal/memory budget tooling.
