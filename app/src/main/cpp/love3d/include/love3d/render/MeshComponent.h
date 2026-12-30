// LOVE3D — mesh renderer component (ECS).
// Zlib license.
#pragma once

#include "love3d/scene/Component.h"
#include "love3d/render/MeshData.h"

#include <utility>

namespace love3d
{

class MeshComponent : public Component
{
public:
    explicit MeshComponent(Entity e) : Component(e) {}
    explicit MeshComponent(Entity e, MeshData mesh) : Component(e), mesh(std::move(mesh)) {}

    const char *typeName() const override { return "Mesh"; }
    Component *clone() const override { return new MeshComponent(getEntity(), mesh); }

    MeshData mesh;
    bool castShadow = true;
    bool receiveShadow = true;
};

} // namespace love3d
