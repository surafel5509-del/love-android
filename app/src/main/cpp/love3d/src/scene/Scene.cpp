// LOVE3D — Scene (ECS + scene graph) implementation.
// Zlib license.
#include "love3d/scene/Scene.h"

#include <algorithm>
#include <functional>
#include <unordered_set>

namespace love3d
{

Scene::Scene()
{
    root = allocateEntity();
}

Entity Scene::allocateEntity()
{
    Entity e(nextId++, 0);
    Node n;
    n.generation = 0;
    entities.emplace(e.id, std::move(n));
    return e;
}

Entity Scene::createEntity()
{
    Entity e = allocateEntity();
    entities[e.id].generation = 0;
    entityList.push_back(e);
    return e;
}

bool Scene::isValid(Entity e) const
{
    auto it = entities.find(e.id);
    if (it == entities.end())
        return false;
    return it->second.generation == e.generation;
}

void Scene::destroyEntity(Entity e)
{
    destroyRecursive(e);
}

void Scene::destroyRecursive(Entity e)
{
    auto it = entities.find(e.id);
    if (it == entities.end() || it->second.generation != e.generation)
        return;

    // Detach from parent and remove from entity list.
    if (!it->second.parent.isNull() && isValid(it->second.parent))
    {
        auto &pchildren = entities[it->second.parent.id].children;
        pchildren.erase(std::remove_if(pchildren.begin(), pchildren.end(),
                        [&](const Entity &c) { return c == e; }), pchildren.end());
    }
    entityList.erase(std::remove_if(entityList.begin(), entityList.end(),
                     [&](const Entity &c) { return c == e; }), entityList.end());

    // Recurse into children first (so their ids are freed before we recycle).
    auto children = it->second.children;
    for (auto child : children)
        destroyRecursive(child);

    // Bump generation so stale handles become invalid, then erase.
    ++it->second.generation;
    entities.erase(it);
}

void Scene::detachChildren(Entity e)
{
    auto it = entities.find(e.id);
    if (it == entities.end())
        return;
    for (auto child : it->second.children)
    {
        auto &cn = entities[child.id];
        cn.parent = Entity(0, 0);
    }
    it->second.children.clear();
}

Transform &Scene::getTransform(Entity e)
{
    return entities[e.id].transform;
}

const Transform &Scene::getTransform(Entity e) const
{
    return entities.at(e.id).transform;
}

void Scene::setParent(Entity e, Entity parent)
{
    auto it = entities.find(e.id);
    if (it == entities.end())
        return;

    // Detach from current parent.
    if (!it->second.parent.isNull() && isValid(it->second.parent))
    {
        auto &pchildren = entities[it->second.parent.id].children;
        pchildren.erase(std::remove_if(pchildren.begin(), pchildren.end(),
                        [&](const Entity &c) { return c == e; }), pchildren.end());
    }

    if (parent.isNull() || parent == e)
    {
        it->second.parent = Entity(0, 0);
        return;
    }
    // Prevent making a node its own ancestor (simple cycle guard).
    if (parent == e)
    {
        it->second.parent = Entity(0, 0);
        return;
    }
    auto pit = entities.find(parent.id);
    if (pit == entities.end() || pit->second.generation != parent.generation)
    {
        it->second.parent = Entity(0, 0);
        return;
    }

    it->second.parent = parent;
    pit->second.children.push_back(e);
}

Entity Scene::getParent(Entity e) const
{
    auto it = entities.find(e.id);
    if (it == entities.end())
        return Entity::null();
    return it->second.parent;
}

const std::vector<Entity> &Scene::getChildren(Entity e) const
{
    static const std::vector<Entity> empty;
    auto it = entities.find(e.id);
    if (it == entities.end())
        return empty;
    return it->second.children;
}

void Scene::removeComponent(Entity e, Component *c)
{
    auto it = entities.find(e.id);
    if (it == entities.end())
        return;
    auto &comps = it->second.components;
    comps.erase(std::remove_if(comps.begin(), comps.end(),
                [&](const std::unique_ptr<Component> &p) { return p.get() == c; }),
                comps.end());
}

bool Scene::hasComponent(Entity e, const std::string &typeName) const
{
    auto it = entities.find(e.id);
    if (it == entities.end())
        return false;
    for (auto &c : it->second.components)
        if (std::string(c->typeName()) == typeName)
            return true;
    return false;
}

const std::vector<std::unique_ptr<Component>> &Scene::getRawComponents(Entity e) const
{
    static const std::vector<std::unique_ptr<Component>> empty;
    auto it = entities.find(e.id);
    if (it == entities.end())
        return empty;
    return it->second.components;
}

void Scene::addRawComponent(Entity e, std::unique_ptr<Component> c)
{
    auto it = entities.find(e.id);
    if (it == entities.end() || it->second.generation != e.generation)
        return;
    if (!c)
        return;
    c->setEntity(e);
    it->second.components.push_back(std::move(c));
}

void Scene::update()
{
    // Topological order by depth (parents before children), with a cycle guard.
    std::unordered_map<uint32_t, int> depth;
    std::vector<Entity> order;
    std::unordered_set<uint32_t> visiting;

    std::function<int(Entity)> computeDepth = [&](Entity e) -> int
    {
        auto it = entities.find(e.id);
        if (it == entities.end() || !it->second.active)
            return 0;
        auto d = depth.find(e.id);
        if (d != depth.end())
            return d->second;
        if (visiting.count(e.id))
            return 0; // cycle: treat as root
        visiting.insert(e.id);
        int d0 = 0;
        if (!it->second.parent.isNull() && isValid(it->second.parent) && it->second.parent.id != e.id)
            d0 = 1 + computeDepth(it->second.parent);
        visiting.erase(e.id);
        depth[e.id] = d0;
        order.push_back(e);
        return d0;
    };

    for (auto &kv : entities)
        computeDepth(Entity(kv.first, kv.second.generation));

    std::stable_sort(order.begin(), order.end(), [&](const Entity &a, const Entity &b)
    {
        return depth[a.id] < depth[b.id];
    });

    for (auto e : order)
    {
        auto &n = entities[e.id];
        Mat4 parentWorld = Mat4::identity();
        if (!n.parent.isNull() && isValid(n.parent) && n.parent.id != e.id)
            parentWorld = entities[n.parent.id].transform.getWorldMatrix();
        n.transform.updateWorldMatrix(parentWorld);
    }
}

Entity Scene::cloneEntity(Entity e, bool recursive)
{
    auto it = entities.find(e.id);
    if (it == entities.end() || it->second.generation != e.generation)
        return Entity::null();

    Entity clone = allocateEntity();
    Node &src = it->second;
    Node &dst = entities[clone.id];

    dst.transform = src.transform;
    dst.active = src.active;

    for (auto &c : src.components)
    {
        std::unique_ptr<Component> cc(c->clone());
        cc->setEntity(clone);
        dst.components.push_back(std::move(cc));
    }

    if (recursive)
    {
        for (auto child : src.children)
        {
            Entity cc = cloneEntity(child, true);
            if (cc != Entity::null())
            {
                dst.children.push_back(cc);
                entities[cc.id].parent = clone;
            }
        }
    }

    entityList.push_back(clone);
    return clone;
}

} // namespace love3d
