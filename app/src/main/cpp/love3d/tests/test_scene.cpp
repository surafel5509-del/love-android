#include "test_framework.h"
#include "love3d/scene/Scene.h"
#include "love3d/scene/Prefab.h"

using namespace love3d;

// A simple test component.
class LabelComponent : public Component
{
public:
    explicit LabelComponent(Entity e, std::string label = "") : Component(e), label(std::move(label)) {}
    const char *typeName() const override { return "Label"; }
    Component *clone() const override { return new LabelComponent(getEntity(), label); }
    std::string label;
};

TEST(scene_create_and_destroy)
{
    Scene s;
    Entity a = s.createEntity();
    CHECK(s.isValid(a));
    CHECK_EQ(s.getEntityCount(), (size_t)1);
    s.destroyEntity(a);
    CHECK(!s.isValid(a));
    CHECK_EQ(s.getEntityCount(), (size_t)0);
}

TEST(scene_entity_generation_guard)
{
    Scene s;
    Entity a = s.createEntity();
    s.destroyEntity(a);
    // The destroyed handle must remain invalid even after new entities are made.
    CHECK(!s.isValid(a));
    Entity b = s.createEntity();
    CHECK(s.isValid(b));
    CHECK(b != a);
    // Destroying b must not affect the (already invalid) a.
    s.destroyEntity(b);
    CHECK(!s.isValid(b));
    CHECK(!s.isValid(a));
}

TEST(scene_hierarchy_world_matrix)
{
    Scene s;
    Entity parent = s.createEntity();
    Entity child = s.createEntity();
    s.setParent(child, parent);

    s.getTransform(parent).setPosition(10, 0, 0);
    s.getTransform(child).setPosition(0, 0, 0);
    s.update();

    Vec3 wp = s.getTransform(child).getWorldMatrix().getTranslation();
    CHECK_NEAR(wp.x, 10, 1e-4);
    CHECK_NEAR(wp.y, 0, 1e-4);
    CHECK_NEAR(wp.z, 0, 1e-4);
}

TEST(scene_hierarchy_scale_and_rotate)
{
    Scene s;
    Entity parent = s.createEntity();
    Entity child = s.createEntity();
    s.setParent(child, parent);

    s.getTransform(parent).setPosition(0, 0, 0);
    s.getTransform(parent).setScale(2, 2, 2);
    s.getTransform(child).setPosition(1, 0, 0);
    s.update();

    Vec3 wp = s.getTransform(child).getWorldMatrix().getTranslation();
    // child local (1,0,0) scaled by parent (2,2,2) => (2,0,0)
    CHECK_NEAR(wp.x, 2, 1e-4);
}

TEST(scene_components_add_get_remove)
{
    Scene s;
    Entity e = s.createEntity();
    LabelComponent *l = s.addComponent<LabelComponent>(e, "hello");
    CHECK(l != nullptr);
    CHECK(std::string(l->label) == "hello");
    CHECK(s.hasComponent(e, "Label"));

    auto *got = s.getComponent<LabelComponent>(e);
    CHECK(got == l);

    s.removeComponent(e, l);
    CHECK(!s.hasComponent(e, "Label"));
    CHECK(s.getComponent<LabelComponent>(e) == nullptr);
}

TEST(scene_clone_deep)
{
    Scene s;
    Entity parent = s.createEntity();
    Entity child = s.createEntity();
    s.setParent(child, parent);
    s.addComponent<LabelComponent>(parent, "p");
    s.addComponent<LabelComponent>(child, "c");
    s.getTransform(parent).setPosition(5, 0, 0);
    s.getTransform(child).setPosition(1, 0, 0);
    s.update();

    Entity cp = s.cloneEntity(parent, true);
    CHECK(s.isValid(cp));
    CHECK(cp != parent);

    auto *cl = s.getComponent<LabelComponent>(cp);
    CHECK(cl != nullptr);
    CHECK(std::string(cl->label) == "p");

    // child clone should exist and be parented to cp
    CHECK_EQ(s.getChildren(cp).size(), (size_t)1);
    Entity cc = s.getChildren(cp)[0];
    auto *ccl = s.getComponent<LabelComponent>(cc);
    CHECK(ccl != nullptr);
    CHECK(std::string(ccl->label) == "c");

    s.update();
    Vec3 wp = s.getTransform(cc).getWorldMatrix().getTranslation();
    // cp at (5,0,0), cc local (1,0,0) => (6,0,0)
    CHECK_NEAR(wp.x, 6, 1e-4);
}

TEST(prefab_roundtrip_and_instantiate)
{
    Prefab::clearFactories();
    Prefab::registerFactory("Label", [](Entity e) -> Component * {
        return new LabelComponent(e, "from-prefab");
    });

    Scene s;
    Entity e = s.createEntity();
    s.addComponent<LabelComponent>(e, "orig");
    s.getTransform(e).setPosition(3, 4, 5);
    s.getTransform(e).setScale(2, 2, 2);

    Prefab p = Prefab::fromEntity(s, e);
    CHECK_EQ(p.getComponentTypes().size(), (size_t)1);
    CHECK(p.getComponentTypes()[0] == "Label");

    // serialize / deserialize
    auto kv = p.serialize();
    Prefab p2;
    p2.deserialize(kv);
    CHECK_NEAR(p2.getPosition().x, 3, 1e-4);
    CHECK_NEAR(p2.getPosition().y, 4, 1e-4);
    CHECK_NEAR(p2.getPosition().z, 5, 1e-4);
    CHECK_NEAR(p2.getScale().x, 2, 1e-4);
    CHECK_EQ(p2.getComponentTypes().size(), (size_t)1);

    // instantiate into a fresh scene
    Scene s2;
    Entity inst = p2.instantiate(s2);
    CHECK(s2.isValid(inst));
    auto *l = s2.getComponent<LabelComponent>(inst);
    CHECK(l != nullptr);
    CHECK(std::string(l->label) == "from-prefab");
    CHECK_NEAR(s2.getTransform(inst).getPosition().x, 3, 1e-4);
}
