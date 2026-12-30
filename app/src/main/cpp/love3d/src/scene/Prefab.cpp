// LOVE3D — Prefab implementation.
// Zlib license.
#include "love3d/scene/Prefab.h"
#include "love3d/scene/Scene.h"

#include <sstream>

namespace love3d
{

std::unordered_map<std::string, Prefab::Factory> &Prefab::registry()
{
    static std::unordered_map<std::string, Factory> r;
    return r;
}

void Prefab::registerFactory(const std::string &typeName, Factory f)
{
    registry()[typeName] = std::move(f);
}

bool Prefab::hasFactory(const std::string &typeName)
{
    return registry().count(typeName) > 0;
}

void Prefab::clearFactories()
{
    registry().clear();
}

Prefab Prefab::fromEntity(const Scene &scene, Entity e)
{
    Prefab p;
    if (!scene.isValid(e))
        return p;
    const Transform &t = scene.getTransform(e);
    p.position = t.getPosition();
    p.rotation = t.getRotation();
    p.scale = t.getScale();
    for (const auto &c : scene.getRawComponents(e))
        p.componentTypes.push_back(c->typeName());
    return p;
}

Entity Prefab::instantiate(Scene &scene) const
{
    Entity e = scene.createEntity();
    Transform &t = scene.getTransform(e);
    t.setPosition(position);
    t.setRotation(rotation);
    t.setScale(scale);

    for (const auto &type : componentTypes)
    {
        auto it = registry().find(type);
        if (it == registry().end())
            continue; // unknown component type: skip (editor can log this)
        std::unique_ptr<Component> c(it->second(e));
        scene.addRawComponent(e, std::move(c));
    }
    return e;
}

std::vector<std::pair<std::string, std::string>> Prefab::serialize() const
{
    std::vector<std::pair<std::string, std::string>> kv;
    kv.emplace_back("position",
        std::to_string(position.x) + "," + std::to_string(position.y) + "," + std::to_string(position.z));
    kv.emplace_back("scale",
        std::to_string(scale.x) + "," + std::to_string(scale.y) + "," + std::to_string(scale.z));
    kv.emplace_back("rotation",
        std::to_string(rotation.x) + "," + std::to_string(rotation.y) + "," +
        std::to_string(rotation.z) + "," + std::to_string(rotation.w));
    kv.emplace_back("components", [&] {
        std::ostringstream os;
        for (size_t i = 0; i < componentTypes.size(); ++i) {
            if (i) os << ";";
            os << componentTypes[i];
        }
        return os.str();
    }());
    return kv;
}

bool Prefab::deserialize(const std::vector<std::pair<std::string, std::string>> &kv)
{
    for (const auto &p : kv)
    {
        if (p.first == "position")
        {
            auto a = std::stringstream(p.second);
            a >> position.x; a.ignore(); a >> position.y; a.ignore(); a >> position.z;
        }
        else if (p.first == "scale")
        {
            auto a = std::stringstream(p.second);
            a >> scale.x; a.ignore(); a >> scale.y; a.ignore(); a >> scale.z;
        }
        else if (p.first == "rotation")
        {
            auto a = std::stringstream(p.second);
            a >> rotation.x; a.ignore(); a >> rotation.y; a.ignore();
            a >> rotation.z; a.ignore(); a >> rotation.w;
        }
        else if (p.first == "components")
        {
            componentTypes.clear();
            std::stringstream ss(p.second);
            std::string token;
            while (std::getline(ss, token, ';'))
                if (!token.empty())
                    componentTypes.push_back(token);
        }
    }
    return true;
}

} // namespace love3d
