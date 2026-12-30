// LOVE3D — prefab (reusable, serializable entity template).
// Zlib license.
#pragma once

#include "love3d/scene/Entity.h"
#include "love3d/scene/Component.h"
#include "love3d/L3DTypes.h"

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace love3d
{

class Scene;

// A Prefab is a serializable snapshot of an entity's transform and the list of
// component types it carries. `instantiate` rebuilds a live entity in a Scene
// using a component factory registry (type name -> factory).
class Prefab
{
public:
    using Factory = std::function<Component *(Entity)>;

    // Register a component factory by type name.
    static void registerFactory(const std::string &typeName, Factory f);
    static bool hasFactory(const std::string &typeName);
    static void clearFactories();

    Prefab() = default;

    // Capture a live entity's transform + component types into this prefab.
    static Prefab fromEntity(const Scene &scene, Entity e);

    // Build a new entity in `scene` from this prefab. Returns the new entity.
    Entity instantiate(Scene &scene) const;

    // Serialize to a simple key/value form (for editor save / hot reload).
    std::vector<std::pair<std::string, std::string>> serialize() const;
    // Deserialize from the key/value form.
    bool deserialize(const std::vector<std::pair<std::string, std::string>> &kv);

    const Vec3 &getPosition() const { return position; }
    const Quat &getRotation() const { return rotation; }
    const Vec3 &getScale() const { return scale; }
    const std::vector<std::string> &getComponentTypes() const { return componentTypes; }

    void setPosition(const Vec3 &p) { position = p; }
    void setRotation(const Quat &q) { rotation = q; }
    void setScale(const Vec3 &s) { scale = s; }

private:
    Vec3 position{0, 0, 0};
    Quat rotation{0, 0, 0, 1};
    Vec3 scale{1, 1, 1};
    std::vector<std::string> componentTypes;

    static std::unordered_map<std::string, Factory> &registry();
};

} // namespace love3d
