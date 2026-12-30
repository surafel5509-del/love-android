// LOVE3D — scene graph + entity-component system.
// Zlib license.
#pragma once

#include "love3d/scene/Entity.h"
#include "love3d/scene/Component.h"
#include "love3d/scene/Transform.h"
#include "love3d/L3DTypes.h"

#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace love3d
{

class Scene
{
public:
    Scene();

    // ---- Entity lifecycle -------------------------------------------------
    Entity createEntity();
    void destroyEntity(Entity e);
    bool isValid(Entity e) const;
    size_t getEntityCount() const { return entityList.size(); }

    // Every entity owns a Transform (the scene-graph node).
    Transform &getTransform(Entity e);
    const Transform &getTransform(Entity e) const;

    // ---- Hierarchy --------------------------------------------------------
    void setParent(Entity e, Entity parent);
    Entity getParent(Entity e) const;
    const std::vector<Entity> &getChildren(Entity e) const;
    Entity getRoot() const { return root; }

    // ---- Components -------------------------------------------------------
    template <typename T, typename... Args>
    T *addComponent(Entity e, Args &&...args)
    {
        static_assert(std::is_base_of<Component, T>::value, "T must derive from Component");
        auto it = entities.find(e.id);
        if (it == entities.end() || it->second.generation != e.generation)
            return nullptr;
        auto c = std::unique_ptr<T>(new T(e, std::forward<Args>(args)...));
        T *raw = c.get();
        it->second.components.push_back(std::move(c));
        return raw;
    }

    template <typename T>
    T *getComponent(Entity e)
    {
        auto it = entities.find(e.id);
        if (it == entities.end() || it->second.generation != e.generation)
            return nullptr;
        for (auto &c : it->second.components)
            if (auto *t = dynamic_cast<T *>(c.get()))
                return t;
        return nullptr;
    }

    template <typename T>
    const T *getComponent(Entity e) const
    {
        auto it = entities.find(e.id);
        if (it == entities.end() || it->second.generation != e.generation)
            return nullptr;
        for (auto &c : it->second.components)
            if (auto *t = dynamic_cast<const T *>(c.get()))
                return t;
        return nullptr;
    }

    void removeComponent(Entity e, Component *c);
    bool hasComponent(Entity e, const std::string &typeName) const;

    // Raw component access (for serialization / editor introspection).
    const std::vector<std::unique_ptr<Component>> &getRawComponents(Entity e) const;
    // Attach an already-constructed component (used by factories / prefabs).
    void addRawComponent(Entity e, std::unique_ptr<Component> c);

    // ---- Update -----------------------------------------------------------
    // Recompute local/world matrices for the whole hierarchy (parent-first).
    void update();

    // ---- Cloning (prefab / duplication) -----------------------------------
    // Deep-clone an entity and its children into new entities. Returns the
    // clone of `e`. Used by Prefab::instantiate and editor "duplicate".
    Entity cloneEntity(Entity e, bool recursive = true);

    // Iterate all active entities.
    const std::vector<Entity> &getEntities() const { return entityList; }

private:
    struct Node
    {
        uint32_t generation = 0;
        Transform transform;
        std::vector<std::unique_ptr<Component>> components;
        Entity parent{0, 0};
        std::vector<Entity> children;
        bool active = true;
    };

    uint32_t nextId = 1;
    std::unordered_map<uint32_t, Node> entities;
    std::vector<Entity> entityList;
    Entity root;

    Entity allocateEntity();
    void destroyRecursive(Entity e);
    void detachChildren(Entity e);
};

} // namespace love3d
