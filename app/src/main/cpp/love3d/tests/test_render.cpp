// LOVE3D — tests for the rendering core (render device, render list, lights, mesh).
// Zlib license.
#include "test_framework.h"
#include "love3d/render/RenderDevice.h"
#include "love3d/render/RenderList.h"
#include "love3d/render/Light.h"
#include "love3d/render/Mesh.h"
#include "love3d/render/Camera.h"

#include <memory>

using namespace love3d;

TEST(render_null_device_records_state)
{
    NullRenderDevice dev;
    dev.setViewport(0, 0, 800, 600);
    dev.setCullMode(CullMode::FRONT);
    dev.setBlendMode(BlendMode::ALPHA);
    dev.setClearColor(Vec4(0.1f, 0.2f, 0.3f, 1.0f));
    dev.clear(true, true, false);

    CHECK_EQ(dev.state().viewport[2], 800);
    CHECK_EQ(dev.state().viewport[3], 600);
    CHECK(dev.state().cull == CullMode::FRONT);
    CHECK(dev.state().blend == BlendMode::ALPHA);
    CHECK_NEAR(dev.state().clearColor.x, 0.1f, 1e-5);
}

TEST(render_null_device_records_draw_calls)
{
    NullRenderDevice dev;
    MeshData mesh;
    mesh.positions = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    mesh.indices = {0, 1, 2};
    mesh.computeBounds();

    Material mat;
    DrawCall call;
    call.mesh = &mesh;
    call.material = &mat;
    call.instanceCount = 4;
    dev.draw(call);

    CHECK_EQ(dev.drawCalls().size(), (size_t)1);
    CHECK(dev.drawCalls()[0].mesh == &mesh);
    CHECK_EQ(dev.drawCalls()[0].instanceCount, 4);
}

TEST(render_mesh_computes_world_bounds)
{
    Mesh mesh;
    auto md = std::make_shared<MeshData>();
    md->positions = {-1, -1, -1, 1, -1, -1, -1, 1, -1, 1, 1, -1};
    md->indices = {0, 1, 2, 1, 3, 2};
    md->computeBounds();
    mesh.setMeshData(md);

    Mat4 world = Mat4::translation(Vec3(10, 5, 0));
    AABB wb = mesh.computeWorldBounds(world);
    CHECK_NEAR(wb.min.x, 9.0f, 1e-4);
    CHECK_NEAR(wb.max.x, 11.0f, 1e-4);
    CHECK_NEAR(wb.min.y, 4.0f, 1e-4);
}

TEST(render_mesh_instancing)
{
    Mesh mesh;
    auto md = std::make_shared<MeshData>();
    md->positions = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    md->indices = {0, 1, 2};
    md->computeBounds();
    mesh.setMeshData(md);

    CHECK(!mesh.isInstanced());
    mesh.setInstanceTransforms({Mat4::translation(Vec3(0, 0, 0)),
                                Mat4::translation(Vec3(5, 0, 0))});
    CHECK(mesh.isInstanced());
    CHECK_EQ(mesh.getInstanceTransforms().size(), (size_t)2);
    mesh.clearInstances();
    CHECK(!mesh.isInstanced());
}

TEST(render_light_directional_evaluate)
{
    Light l;
    l.type = LightType::DIRECTIONAL;
    l.position = Vec3(0, 1, 0); // direction TO the light (above)
    l.color = Vec3(1, 1, 1);
    l.intensity = 2.0f;

    Vec3 n(0, 1, 0); // surface facing up
    Vec3 p(0, 0, 0);
    Vec3 result = l.evaluate(p, n);
    // n.dot(toLight) = 1, intensity 2 -> 2
    CHECK_NEAR(result.x, 2.0f, 1e-4);
    CHECK_NEAR(result.y, 2.0f, 1e-4);
}

TEST(render_light_point_attenuation)
{
    Light l;
    l.type = LightType::POINT;
    l.position = Vec3(0, 2, 0);
    l.intensity = 1.0f;
    l.range = 4.0f;

    Vec3 n(0, 1, 0);
    Vec3 nearP = Vec3(0, 1, 0); // 1 unit from light
    Vec3 farP = Vec3(0, 5, 0);  // 3 units from light

    Vec3 rNear = l.evaluate(nearP, n);
    Vec3 rFar = l.evaluate(farP, n);
    CHECK(rNear.y > rFar.y);
}

TEST(render_light_system_sums)
{
    LightSystem sys;
    Light l1;
    l1.type = LightType::DIRECTIONAL;
    l1.position = Vec3(0, 1, 0);
    l1.intensity = 1.0f;
    Light l2;
    l2.type = LightType::DIRECTIONAL;
    l2.position = Vec3(0, 1, 0);
    l2.color = Vec3(0, 1, 0);
    l2.intensity = 1.0f;
    sys.add(l1);
    sys.add(l2);

    Vec3 result = sys.evaluate(Vec3(0, 0, 0), Vec3(0, 1, 0));
    CHECK_NEAR(result.y, 2.0f, 1e-4);
    CHECK_EQ(sys.count(), (size_t)2);
}

TEST(render_renderlist_culls_outside_frustum)
{
    RenderList list;
    MeshData mesh;
    mesh.positions = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    mesh.indices = {0, 1, 2};
    mesh.computeBounds();

    Material mat;
    // Item right in front of the camera.
    list.add(&mesh, &mat, Mat4::translation(Vec3(0, 0, -5)));
    // Item far behind the camera.
    list.add(&mesh, &mat, Mat4::translation(Vec3(0, 0, 20)));

    Camera cam;
    cam.setPosition(Vec3(0, 0, 0));
    cam.lookAt(Vec3(0, 0, 0), Vec3(0, 0, -1), Vec3(0, 1, 0));
    cam.setPerspective(HALF_PI, 1.0f, 0.1f, 100.0f);
    cam.update();

    auto visible = list.cull(cam);
    // Only the near item should be visible.
    CHECK_EQ(visible.size(), (size_t)1);
    CHECK_NEAR(visible[0].world.getTranslation().z, -5.0f, 1e-4);
}

TEST(render_renderlist_submit_sorts_opaque_first)
{
    RenderList list;
    MeshData mesh;
    mesh.positions = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    mesh.indices = {0, 1, 2};
    mesh.computeBounds();

    Material opaque;
    Material trans;
    trans.transparent = true;

    list.add(&mesh, &opaque, Mat4::translation(Vec3(0, 0, -3)));
    list.add(&mesh, &trans, Mat4::translation(Vec3(0, 0, -5)));

    Camera cam;
    cam.setPosition(Vec3(0, 0, 0));
    cam.lookAt(Vec3(0, 0, 0), Vec3(0, 0, -1), Vec3(0, 1, 0));
    cam.setPerspective(HALF_PI, 1.0f, 0.1f, 100.0f);
    cam.update();

    NullRenderDevice dev;
    list.submit(dev, cam);
    CHECK_EQ(dev.drawCalls().size(), (size_t)2);
    // Opaque must be submitted first.
    CHECK(!dev.drawCalls()[0].material->transparent);
    CHECK(dev.drawCalls()[1].material->transparent);
}
