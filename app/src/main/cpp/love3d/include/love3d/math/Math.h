// LOVE3D — self-contained math library.
// Zlib license (matches the LÖVE project). Original work for the LOVE-Android 3D engine.
#pragma once

#include <cmath>
#include <cstdint>
#include <array>
#include <algorithm>
#include <vector>

namespace love3d
{
namespace math
{

struct Vec4;

constexpr float PI = 3.14159265358979323846f;
constexpr float TWO_PI = 2.0f * PI;
constexpr float HALF_PI = PI * 0.5f;
constexpr float DEG_TO_RAD = PI / 180.0f;
constexpr float RAD_TO_DEG = 180.0f / PI;

inline float degToRad(float d) { return d * DEG_TO_RAD; }
inline float radToDeg(float r) { return r * RAD_TO_DEG; }
inline float clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float smoothstep(float t) { t = clamp(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
inline float smoothstep(float edge0, float edge1, float x) {
    float t = clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

// ---------------------------------------------------------------------------
// Vec2
// ---------------------------------------------------------------------------
struct Vec2
{
    float x = 0.0f, y = 0.0f;
    Vec2() = default;
    Vec2(float x_, float y_) : x(x_), y(y_) {}

    Vec2 operator+(const Vec2 &o) const { return Vec2(x + o.x, y + o.y); }
    Vec2 operator-(const Vec2 &o) const { return Vec2(x - o.x, y - o.y); }
    Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
    Vec2 operator/(float s) const { return Vec2(x / s, y / s); }
    friend Vec2 operator*(float s, const Vec2 &v) { return Vec2(v.x * s, v.y * s); }
    Vec2 &operator+=(const Vec2 &o) { x += o.x; y += o.y; return *this; }
    Vec2 &operator*=(float s) { x *= s; y *= s; return *this; }

    float lengthSquared() const { return x * x + y * y; }
    float length() const { return std::sqrt(lengthSquared()); }
    Vec2 normalized() const { float len = length(); return len < 1e-12f ? Vec2(0,0) : Vec2(x/len, y/len); }
    Vec2 lerp(const Vec2 &o, float t) const { return Vec2(x + (o.x - x) * t, y + (o.y - y) * t); }
};

// ---------------------------------------------------------------------------
// Vec3
// ---------------------------------------------------------------------------
struct Vec3
{
    float x = 0.0f, y = 0.0f, z = 0.0f;

    Vec3() = default;
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    explicit Vec3(float s) : x(s), y(s), z(s) {}

    static Vec3 zero() { return Vec3(0, 0, 0); }
    static Vec3 one() { return Vec3(1, 1, 1); }
    static Vec3 unitX() { return Vec3(1, 0, 0); }
    static Vec3 unitY() { return Vec3(0, 1, 0); }
    static Vec3 unitZ() { return Vec3(0, 0, 1); }

    Vec3 operator+(const Vec3 &o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator-(const Vec3 &o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator-() const { return Vec3(-x, -y, -z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    Vec3 operator/(float s) const { return Vec3(x / s, y / s, z / s); }
    Vec3 operator*(const Vec3 &o) const { return Vec3(x * o.x, y * o.y, z * o.z); }
    friend Vec3 operator*(float s, const Vec3 &v) { return Vec3(v.x * s, v.y * s, v.z * s); }
    Vec3 operator+(float s) const { return Vec3(x + s, y + s, z + s); }
    Vec3 operator-(float s) const { return Vec3(x - s, y - s, z - s); }

    Vec3 &operator+=(const Vec3 &o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3 &operator-=(const Vec3 &o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3 &operator*=(float s) { x *= s; y *= s; z *= s; return *this; }

    float dot(const Vec3 &o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3 &o) const
    {
        return Vec3(y * o.z - z * o.y,
                    z * o.x - x * o.z,
                    x * o.y - y * o.x);
    }
    float lengthSquared() const { return x * x + y * y + z * z; }
    float length() const { return std::sqrt(lengthSquared()); }
    float distanceSquared(const Vec3 &o) const { return (*this - o).lengthSquared(); }
    float distance(const Vec3 &o) const { return std::sqrt(distanceSquared(o)); }

    Vec3 normalized() const
    {
        float len = length();
        if (len < 1e-12f) return Vec3(0, 0, 0);
        return *this / len;
    }
    Vec3 &normalize() { *this = normalized(); return *this; }

    Vec3 lerp(const Vec3 &o, float t) const { return Vec3(x + (o.x - x) * t, y + (o.y - y) * t, z + (o.z - z) * t); }

    // Transform by a 4x4 matrix (treats this as a point, w=1).
    Vec3 transform(const class Mat4 &m) const;
    // Transform as a direction (w=0).
    Vec3 transformDir(const class Mat4 &m) const;
    // Raw homogeneous clip-space coordinates (Vec4, w not divided out).
    Vec4 transformClip(const class Mat4 &m) const;
};

// ---------------------------------------------------------------------------
// Vec4
// ---------------------------------------------------------------------------
struct Vec4
{
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
    Vec4() = default;
    Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    Vec4(const Vec3 &v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
    Vec4 operator*(float s) const { return Vec4(x * s, y * s, z * s, w * s); }
};

// ---------------------------------------------------------------------------
// Mat4 — column-major (matches GLSL / OpenGL).
// m[col * 4 + row]
// ---------------------------------------------------------------------------
class Mat4
{
public:
    std::array<float, 16> m{ {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1} };

    Mat4() = default;

    static Mat4 identity();
    static Mat4 translation(const Vec3 &t);
    static Mat4 translation(float x, float y, float z);
    static Mat4 scaling(const Vec3 &s);
    static Mat4 scaling(float x, float y, float z);
    static Mat4 rotation(const class Quat &q);
    static Mat4 rotationAxisAngle(const Vec3 &axis, float angleRad);
    static Mat4 rotationEuler(float xRad, float yRad, float zRad);
    static Mat4 perspective(float fovYRad, float aspect, float zNear, float zFar);
    static Mat4 ortho(float left, float right, float bottom, float top, float zNear, float zFar);
    static Mat4 lookAt(const Vec3 &eye, const Vec3 &center, const Vec3 &up);

    Mat4 operator*(const Mat4 &o) const;
    Mat4 &operator*=(const Mat4 &o) { *this = *this * o; return *this; }

    Mat4 transpose() const;
    Mat4 inverse() const;
    float determinant() const;

    // Column access (column-major).
    const float *col(int c) const { return &m[c * 4]; }
    float &at(int col, int row) { return m[col * 4 + row]; }
    float at(int col, int row) const { return m[col * 4 + row]; }

    Vec3 getTranslation() const { return Vec3(m[12], m[13], m[14]); }
    void setTranslation(const Vec3 &t) { m[12] = t.x; m[13] = t.y; m[14] = t.z; }
};

// ---------------------------------------------------------------------------
// Quat — unit quaternion for rotations.
// ---------------------------------------------------------------------------
class Quat
{
public:
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;

    Quat() = default;
    Quat(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}

    static Quat identity() { return Quat(0, 0, 0, 1); }
    static Quat fromAxisAngle(const Vec3 &axis, float angleRad);
    static Quat fromEuler(float xRad, float yRad, float zRad);

    Quat normalized() const;
    float length() const { return std::sqrt(x * x + y * y + z * z + w * w); }
    float lengthSquared() const { return x * x + y * y + z * z + w * w; }
    Quat conjugate() const { return Quat(-x, -y, -z, w); }
    Quat inverse() const { Quat c = conjugate(); float len2 = c.x * c.x + c.y * c.y + c.z * c.z + c.w * c.w; return len2 > 1e-12f ? c / len2 : identity(); }
    Quat operator*(const Quat &o) const;
    Quat operator+(const Quat &o) const { return Quat(x + o.x, y + o.y, z + o.z, w + o.w); }
    Quat operator*(float s) const { return Quat(x * s, y * s, z * s, w * s); }
    Quat operator/(float s) const { return Quat(x / s, y / s, z / s, w / s); }

    Vec3 rotate(const Vec3 &v) const;
    Mat4 toMat4() const;
};

// ---------------------------------------------------------------------------
// Ray
// ---------------------------------------------------------------------------
struct Ray
{
    Vec3 origin;
    Vec3 dir; // assumed normalized
    Ray() = default;
    Ray(const Vec3 &o, const Vec3 &d) : origin(o), dir(d.normalized()) {}
    Vec3 at(float t) const { return origin + dir * t; }
};

// ---------------------------------------------------------------------------
// AABB — axis-aligned bounding box.
// ---------------------------------------------------------------------------
struct AABB
{
    Vec3 min{0,0,0}, max{0,0,0};

    AABB() = default;
    AABB(const Vec3 &mn, const Vec3 &mx) : min(mn), max(mx) {}

    static AABB fromPoints(const std::vector<Vec3> &points);
    static AABB fromCenterHalf(const Vec3 &c, const Vec3 &h) { return AABB(c - h, c + h); }

    Vec3 center() const { return (min + max) * 0.5f; }
    Vec3 halfExtents() const { return (max - min) * 0.5f; }
    Vec3 extents() const { return max - min; }
    float surfaceArea() const;

    bool contains(const Vec3 &p) const { return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y && p.z >= min.z && p.z <= max.z; }
    bool contains(const AABB &o) const { return o.min.x >= min.x && o.max.x <= max.x && o.min.y >= min.y && o.max.y <= max.y && o.min.z >= min.z && o.max.z <= max.z; }
    bool intersects(const AABB &o) const
    {
        return !(o.min.x > max.x || o.max.x < min.x ||
                 o.min.y > max.y || o.max.y < min.y ||
                 o.min.z > max.z || o.max.z < min.z);
    }
    void expand(const AABB &o);
    void expand(const Vec3 &p);
    AABB transformed(const Mat4 &m) const;

    // Slab method. Returns hit distance (>=0) or -1.
    float intersectRay(const Ray &ray) const;
};

// ---------------------------------------------------------------------------
// Frustum — from a view-projection matrix (column-major).
// ---------------------------------------------------------------------------
struct Plane
{
    Vec3 n{0,0,1}; // normalized normal
    float d = 0.0f; // distance from origin along normal
};

struct Frustum
{
    std::array<Plane, 6> planes{};

    // Build from a combined projection*view matrix.
    static Frustum fromViewProjection(const Mat4 &vp);

    enum class Result { OUTSIDE, INTERSECT, INSIDE };
    Result intersects(const AABB &box) const;
    Result contains(const Vec3 &p) const;
    bool intersectsSphere(const Vec3 &c, float r) const;
};

} // namespace math
} // namespace love3d
