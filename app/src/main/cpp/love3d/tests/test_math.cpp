#include "test_framework.h"
#include "love3d/math/Math.h"

using namespace love3d::math;

TEST(math_vec3_basic_ops)
{
    Vec3 a(1, 2, 3), b(4, 5, 6);
    Vec3 c = a + b;
    CHECK_NEAR(c.x, 5, 1e-5);
    CHECK_NEAR(c.y, 7, 1e-5);
    CHECK_NEAR(c.z, 9, 1e-5);
    CHECK_NEAR((b - a).x, 3, 1e-5);
    CHECK_NEAR(a.dot(b), 32.0f, 1e-4);
    Vec3 cr = a.cross(b);
    CHECK_NEAR(cr.x, 2 * 6 - 3 * 5, 1e-5);
    CHECK_NEAR(cr.y, 3 * 4 - 1 * 6, 1e-5);
    CHECK_NEAR(cr.z, 1 * 5 - 2 * 4, 1e-5);
    CHECK_NEAR(a.length(), std::sqrt(14.0f), 1e-4);
    Vec3 n = a.normalized();
    CHECK_NEAR(n.length(), 1.0f, 1e-5);
}

TEST(math_mat4_identity_and_multiply)
{
    Mat4 i = Mat4::identity();
    Mat4 t = Mat4::translation(Vec3(1, 2, 3));
    Mat4 r = i * t;
    Vec3 p = Vec3(0, 0, 0).transform(r);
    CHECK_NEAR(p.x, 1, 1e-5);
    CHECK_NEAR(p.y, 2, 1e-5);
    CHECK_NEAR(p.z, 3, 1e-5);
}

TEST(math_mat4_translation_transform_point)
{
    Mat4 m = Mat4::translation(10, -5, 7);
    Vec3 p = Vec3(1, 1, 1).transform(m);
    CHECK_NEAR(p.x, 11, 1e-5);
    CHECK_NEAR(p.y, -4, 1e-5);
    CHECK_NEAR(p.z, 8, 1e-5);
}

TEST(math_mat4_scaling_transform_point)
{
    Mat4 m = Mat4::scaling(2, 3, 4);
    Vec3 p = Vec3(1, 2, 3).transform(m);
    CHECK_NEAR(p.x, 2, 1e-5);
    CHECK_NEAR(p.y, 6, 1e-5);
    CHECK_NEAR(p.z, 12, 1e-5);
}

TEST(math_mat4_inverse_roundtrip)
{
    Mat4 m = Mat4::translation(Vec3(3, -2, 5))
             * Mat4::rotationEuler(0.3f, 0.7f, -0.2f)
             * Mat4::scaling(Vec3(2, 1.5f, 0.5f));
    Mat4 inv = m.inverse();
    Mat4 prod = m * inv;
    // product should be identity
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
        {
            float expect = (c == r) ? 1.0f : 0.0f;
            CHECK_NEAR(prod.at(c, r), expect, 1e-4);
        }
}

TEST(math_quat_axis_angle_rotates)
{
    // 90 deg around Z should map +X to +Y.
    Quat q = Quat::fromAxisAngle(Vec3::unitZ(), HALF_PI);
    Vec3 r = q.rotate(Vec3::unitX());
    CHECK_NEAR(r.x, 0.0f, 1e-4);
    CHECK_NEAR(r.y, 1.0f, 1e-4);
    CHECK_NEAR(r.z, 0.0f, 1e-4);
}

TEST(math_quat_euler_roundtrip)
{
    Quat q = Quat::fromEuler(0.2f, 0.4f, -0.1f);
    CHECK_NEAR(q.normalized().length(), 1.0f, 1e-5);
    Mat4 m = q.toMat4();
    // Applying the rotation matrix twice equals the quaternion-squared rotation.
    Quat q2 = q * q;
    Mat4 m2 = q2.toMat4();
    Vec3 v = Vec3(1, 2, 3);
    Vec3 a = v.transform(m * m);
    Vec3 b = v.transform(m2);
    CHECK_NEAR(a.x, b.x, 1e-4);
    CHECK_NEAR(a.y, b.y, 1e-4);
    CHECK_NEAR(a.z, b.z, 1e-4);
}

TEST(math_quat_inverse_undoes_rotation)
{
    Quat q = Quat::fromEuler(0.5f, 0.9f, 0.1f);
    Vec3 v(5, 6, 7);
    Vec3 r = q.rotate(v);
    Vec3 back = q.inverse().rotate(r);
    CHECK_NEAR(back.x, v.x, 1e-4);
    CHECK_NEAR(back.y, v.y, 1e-4);
    CHECK_NEAR(back.z, v.z, 1e-4);
}

TEST(math_perspective_maps_near_far)
{
    Mat4 p = Mat4::perspective(HALF_PI, 1.0f, 1.0f, 100.0f);
    // Point on near plane z=-1 maps to clip w, normalized ndc z should be -1.
    Vec3 nearPt(0, 0, -1);
    Vec4 nc = nearPt.transformClip(p);
    float ndc = nc.z / nc.w;
    CHECK_NEAR(ndc, -1.0f, 1e-3);
    Vec3 farPt(0, 0, -100);
    Vec4 fc = farPt.transformClip(p);
    float fndc = fc.z / fc.w;
    CHECK_NEAR(fndc, 1.0f, 1e-2);
}

TEST(math_lookat_positions_camera)
{
    Vec3 eye(0, 0, 5);
    Vec3 center(0, 0, 0);
    Vec3 up(0, 1, 0);
    Mat4 v = Mat4::lookAt(eye, center, up);
    Vec3 origin = eye.transform(v);
    // The camera position maps to the view-space origin.
    CHECK_NEAR(origin.x, 0, 1e-4);
    CHECK_NEAR(origin.y, 0, 1e-4);
    CHECK_NEAR(origin.z, 0, 1e-4);
    // The scene center is 5 units in front (negative z in view space).
    Vec3 scene = center.transform(v);
    CHECK_NEAR(scene.z, -5, 1e-4);
}

TEST(math_aabb_intersect)
{
    AABB a(Vec3(0, 0, 0), Vec3(10, 10, 10));
    AABB b(Vec3(5, 5, 5), Vec3(15, 15, 15));
    AABB c(Vec3(20, 20, 20), Vec3(30, 30, 30));
    CHECK(a.intersects(b));
    CHECK(!a.intersects(c));
    CHECK(a.contains(Vec3(5, 5, 5)));
    CHECK(!a.contains(Vec3(11, 5, 5)));
}

TEST(math_aabb_from_points)
{
    std::vector<Vec3> pts = {{1, 2, 3}, {-1, 5, 0}, {4, -2, 8}};
    AABB box = AABB::fromPoints(pts);
    CHECK_NEAR(box.min.x, -1, 1e-5);
    CHECK_NEAR(box.min.y, -2, 1e-5);
    CHECK_NEAR(box.min.z, 0, 1e-5);
    CHECK_NEAR(box.max.x, 4, 1e-5);
    CHECK_NEAR(box.max.y, 5, 1e-5);
    CHECK_NEAR(box.max.z, 8, 1e-5);
}

TEST(math_aabb_ray_intersect)
{
    AABB box(Vec3(-1, -1, -1), Vec3(1, 1, 1));
    Ray ray(Vec3(0, 0, 5), Vec3(0, 0, -1));
    float t = box.intersectRay(ray);
    CHECK(t >= 0);
    CHECK_NEAR(t, 4.0f, 1e-4); // hits at z=1, distance 5-1=4

    Ray away(Vec3(0, 0, 5), Vec3(0, 0, 1));
    CHECK(box.intersectRay(away) < 0);
}

TEST(math_aabb_transform)
{
    AABB box(Vec3(-1, -1, -1), Vec3(1, 1, 1));
    AABB moved = box.transformed(Mat4::translation(Vec3(10, 0, 0)));
    CHECK_NEAR(moved.min.x, 9, 1e-5);
    CHECK_NEAR(moved.max.x, 11, 1e-5);
}

TEST(math_frustum_contains_and_culls)
{
    Mat4 proj = Mat4::perspective(HALF_PI, 1.0f, 1.0f, 100.0f);
    Mat4 view = Mat4::lookAt(Vec3(0, 0, 5), Vec3(0, 0, 0), Vec3(0, 1, 0));
    Mat4 vp = proj * view;
    Frustum f = Frustum::fromViewProjection(vp);

    // Point in front of camera, near center.
    Vec3 inside = Vec3(0, 0, 0);
    CHECK(f.contains(inside) == Frustum::Result::INSIDE);

    // Point behind camera.
    Vec3 behind = Vec3(0, 0, 10);
    CHECK(f.contains(behind) == Frustum::Result::OUTSIDE);

    // Box in front of camera.
    AABB front(Vec3(-1, -1, -1), Vec3(1, 1, 1));
    CHECK(f.intersects(front) != Frustum::Result::OUTSIDE);

    // Box far behind camera.
    AABB farBehind(Vec3(-1, -1, 10), Vec3(1, 1, 20));
    CHECK(f.intersects(farBehind) == Frustum::Result::OUTSIDE);
}

TEST(math_frustum_sphere)
{
    Mat4 proj = Mat4::perspective(HALF_PI, 1.0f, 1.0f, 100.0f);
    Mat4 view = Mat4::lookAt(Vec3(0, 0, 5), Vec3(0, 0, 0), Vec3(0, 1, 0));
    Frustum f = Frustum::fromViewProjection(proj * view);
    CHECK(f.intersectsSphere(Vec3(0, 0, 0), 0.5f));
    CHECK(!f.intersectsSphere(Vec3(0, 0, 10), 0.5f));
}
