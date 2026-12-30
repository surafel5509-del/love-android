// LOVE3D — component base class for the entity-component system.
// Zlib license.
#pragma once

#include "love3d/scene/Entity.h"

#include <cstdint>

namespace love3d
{

struct Entity;

// Base class for all attachable components. A component is owned by exactly one
// entity in a Scene and is created/destroyed through the Scene.
class Component
{
public:
    explicit Component(Entity entity) : entity(entity) {}
    virtual ~Component() = default;

    Entity getEntity() const { return entity; }
    // Rebind this component to a different owning entity (used when cloning).
    void setEntity(Entity e) { entity = e; }

    // Human-readable type name (e.g. "MeshRenderer").
    virtual const char *typeName() const = 0;
    // Deep-copy this component (for prefab / entity cloning).
    virtual Component *clone() const = 0;

private:
    Entity entity;
};

} // namespace love3d
