// LOVE3D — math implementation.
// Zlib license.
#include "love3d/math/Math.h"

#include <limits>

namespace love3d
{
namespace math
{

// ---- Vec3 --------------------------------------------------------------
// Column-major storage: element (row r, col c) = m.at(c, r). A point transform
// reads across a row: result[r] = sum_c m.at(c, r) * v[c].
Vec3 Vec3::transform(const Mat4 &m) const
{
    float w = m.at(0, 3) * x + m.at(1, 3) * y + m.at(2, 3) * z + m.at(3, 3);
    if (std::abs(w) < 1e-12f) w = 1.0f;
    return Vec3(
        (m.at(0, 0) * x + m.at(1, 0) * y + m.at(2, 0) * z + m.at(3, 0)) / w,
        (m.at(0, 1) * x + m.at(1, 1) * y + m.at(2, 1) * z + m.at(3, 1)) / w,
        (m.at(0, 2) * x + m.at(1, 2) * y + m.at(2, 2) * z + m.at(3, 2)) / w);
}

Vec3 Vec3::transformDir(const Mat4 &m) const
{
    return Vec3(
        m.at(0, 0) * x + m.at(1, 0) * y + m.at(2, 0) * z,
        m.at(0, 1) * x + m.at(1, 1) * y + m.at(2, 1) * z,
        m.at(0, 2) * x + m.at(1, 2) * y + m.at(2, 2) * z);
}

Vec4 Vec3::transformClip(const Mat4 &m) const
{
    return Vec4(
        m.at(0, 0) * x + m.at(1, 0) * y + m.at(2, 0) * z + m.at(3, 0),
        m.at(0, 1) * x + m.at(1, 1) * y + m.at(2, 1) * z + m.at(3, 1),
        m.at(0, 2) * x + m.at(1, 2) * y + m.at(2, 2) * z + m.at(3, 2),
        m.at(0, 3) * x + m.at(1, 3) * y + m.at(2, 3) * z + m.at(3, 3));
}

// ---- Mat4 --------------------------------------------------------------
Mat4 Mat4::identity()
{
    return Mat4();
}

Mat4 Mat4::translation(const Vec3 &t)
{
    Mat4 m;
    m.m = {1,0,0,0, 0,1,0,0, 0,0,1,0, t.x, t.y, t.z, 1};
    return m;
}

Mat4 Mat4::translation(float x, float y, float z) { return translation(Vec3(x, y, z)); }

Mat4 Mat4::scaling(const Vec3 &s)
{
    Mat4 m;
    m.m = {s.x,0,0,0, 0,s.y,0,0, 0,0,s.z,0, 0,0,0,1};
    return m;
}

Mat4 Mat4::scaling(float x, float y, float z) { return scaling(Vec3(x, y, z)); }

Mat4 Mat4::rotation(const Quat &q)
{
    float x = q.x, y = q.y, z = q.z, w = q.w;
    float x2 = x + x, y2 = y + y, z2 = z + z;
    float xx = x * x2, xy = x * y2, xz = x * z2;
    float yy = y * y2, yz = y * z2, zz = z * z2;
    float wx = w * x2, wy = w * y2, wz = w * z2;

    Mat4 m;
    m.m = {
        1 - (yy + zz), xy + wz,       xz - wy,       0,
        xy - wz,       1 - (xx + zz), yz + wx,       0,
        xz + wy,       yz - wx,       1 - (xx + yy), 0,
        0, 0, 0, 1
    };
    return m;
}

Mat4 Mat4::rotationAxisAngle(const Vec3 &axis, float angleRad)
{
    return rotation(Quat::fromAxisAngle(axis, angleRad));
}

Mat4 Mat4::rotationEuler(float xRad, float yRad, float zRad)
{
    return rotation(Quat::fromEuler(xRad, yRad, zRad));
}

Mat4 Mat4::perspective(float fovYRad, float aspect, float zNear, float zFar)
{
    float f = 1.0f / std::tan(fovYRad * 0.5f);
    float nf = 1.0f / (zNear - zFar);
    Mat4 m;
    m.m = {
        f / aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, (zFar + zNear) * nf, -1,
        0, 0, 2 * zFar * zNear * nf, 0
    };
    return m;
}

Mat4 Mat4::ortho(float left, float right, float bottom, float top, float zNear, float zFar)
{
    float lr = 1.0f / (left - right);
    float bt = 1.0f / (bottom - top);
    float nf = 1.0f / (zNear - zFar);
    Mat4 m;
    m.m = {
        -2 * lr, 0, 0, 0,
        0, -2 * bt, 0, 0,
        0, 0, 2 * nf, 0,
        (left + right) * lr, (top + bottom) * bt, (zFar + zNear) * nf, 1
    };
    return m;
}

Mat4 Mat4::lookAt(const Vec3 &eye, const Vec3 &center, const Vec3 &up)
{
    Vec3 z = (eye - center).normalized();
    Vec3 x = up.cross(z).normalized();
    Vec3 y = z.cross(x);

    Mat4 m;
    m.m = {
        x.x, y.x, z.x, 0,
        x.y, y.y, z.y, 0,
        x.z, y.z, z.z, 0,
        -x.dot(eye), -y.dot(eye), -z.dot(eye), 1
    };
    return m;
}

Mat4 Mat4::operator*(const Mat4 &o) const
{
    Mat4 r;
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row)
        {
            float s = 0.0f;
            for (int k = 0; k < 4; ++k)
                s += at(k, row) * o.at(c, k);
            r.at(c, row) = s;
        }
    return r;
}

Mat4 Mat4::transpose() const
{
    Mat4 r;
    for (int c = 0; c < 4; ++c)
        for (int row = 0; row < 4; ++row)
            r.at(c, row) = at(row, c);
    return r;
}

float Mat4::determinant() const
{
    // Row-major view: M[r][c] = at(c, r).
    float M[4][4];
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            M[r][c] = at(c, r);

    auto det3 = [](const float m[3][3]) -> float
    {
        return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
             - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
             + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    };

    float d = 0.0f;
    for (int c = 0; c < 4; ++c)
    {
        float minor[3][3];
        for (int r = 0; r < 3; ++r)
        {
            int rr = (r < c) ? r : r + 1;
            for (int cc = 0; cc < 3; ++cc)
            {
                int ccc = (cc < c) ? cc : cc + 1;
                minor[r][cc] = M[rr][ccc];
            }
        }
        float cof = det3(minor);
        d += ((c & 1) ? -cof : cof) * M[0][c];
    }
    return d;
}

Mat4 Mat4::inverse() const
{
    // Gauss-Jordan elimination on [M | I] (row-major), then map back to
    // column-major storage.
    float M[4][8];
    for (int r = 0; r < 4; ++r)
    {
        for (int c = 0; c < 8; ++c)
            M[r][c] = 0.0f;
        for (int c = 0; c < 4; ++c)
            M[r][c] = at(c, r);
        M[r][4 + r] = 1.0f;
    }

    for (int col = 0; col < 4; ++col)
    {
        // Partial pivot.
        int pivot = col;
        float best = std::fabs(M[col][col]);
        for (int r = col + 1; r < 4; ++r)
            if (std::fabs(M[r][col]) > best) { best = std::fabs(M[r][col]); pivot = r; }
        if (best < 1e-12f)
            return identity(); // singular
        if (pivot != col)
            for (int c = 0; c < 8; ++c)
                std::swap(M[col][c], M[pivot][c]);

        float d = M[col][col];
        for (int c = 0; c < 8; ++c)
            M[col][c] /= d;

        for (int r = 0; r < 4; ++r)
        {
            if (r == col) continue;
            float f = M[r][col];
            if (f == 0.0f) continue;
            for (int c = 0; c < 8; ++c)
                M[r][c] -= f * M[col][c];
        }
    }

    Mat4 inv;
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            inv.at(c, r) = M[r][4 + c];
    return inv;
}

// ---- Quat --------------------------------------------------------------
Quat Quat::fromAxisAngle(const Vec3 &axis, float angleRad)
{
    float s = std::sin(angleRad * 0.5f);
    Vec3 n = axis.normalized();
    return Quat(n.x * s, n.y * s, n.z * s, std::cos(angleRad * 0.5f));
}

Quat Quat::fromEuler(float xRad, float yRad, float zRad)
{
    float cx = std::cos(xRad * 0.5f), sx = std::sin(xRad * 0.5f);
    float cy = std::cos(yRad * 0.5f), sy = std::sin(yRad * 0.5f);
    float cz = std::cos(zRad * 0.5f), sz = std::sin(zRad * 0.5f);

    // ZYX intrinsic order (common for cameras/games).
    return Quat(
        sx * cy * cz - cx * sy * sz,
        cx * sy * cz + sx * cy * sz,
        cx * cy * sz - sx * sy * cz,
        cx * cy * cz + sx * sy * sz);
}

Quat Quat::normalized() const
{
    float len = std::sqrt(x * x + y * y + z * z + w * w);
    if (len < 1e-12f) return identity();
    return Quat(x / len, y / len, z / len, w / len);
}

Quat Quat::operator*(const Quat &o) const
{
    return Quat(
        w * o.x + x * o.w + y * o.z - z * o.y,
        w * o.y - x * o.z + y * o.w + z * o.x,
        w * o.z + x * o.y - y * o.x + z * o.w,
        w * o.w - x * o.x - y * o.y - z * o.z);
}

Vec3 Quat::rotate(const Vec3 &v) const
{
    Vec3 qv(x, y, z);
    Vec3 uv = qv.cross(v);
    Vec3 uuv = qv.cross(uv);
    return v + (uv * w + uuv) * 2.0f;
}

Mat4 Quat::toMat4() const { return Mat4::rotation(*this); }

// ---- AABB --------------------------------------------------------------
AABB AABB::fromPoints(const std::vector<Vec3> &points)
{
    if (points.empty()) return AABB();
    Vec3 mn = points[0], mx = points[0];
    for (const auto &p : points)
    {
        mn.x = std::min(mn.x, p.x); mn.y = std::min(mn.y, p.y); mn.z = std::min(mn.z, p.z);
        mx.x = std::max(mx.x, p.x); mx.y = std::max(mx.y, p.y); mx.z = std::max(mx.z, p.z);
    }
    return AABB(mn, mx);
}

float AABB::surfaceArea() const
{
    Vec3 e = extents();
    return 2.0f * (e.x * e.y + e.y * e.z + e.z * e.x);
}

void AABB::expand(const AABB &o)
{
    min.x = std::min(min.x, o.min.x); min.y = std::min(min.y, o.min.y); min.z = std::min(min.z, o.min.z);
    max.x = std::max(max.x, o.max.x); max.y = std::max(max.y, o.max.y); max.z = std::max(max.z, o.max.z);
}

void AABB::expand(const Vec3 &p)
{
    min.x = std::min(min.x, p.x); min.y = std::min(min.y, p.y); min.z = std::min(min.z, p.z);
    max.x = std::max(max.x, p.x); max.y = std::max(max.y, p.y); max.z = std::max(max.z, p.z);
}

AABB AABB::transformed(const Mat4 &m) const
{
    // Transform all 8 corners, recompute AABB.
    Vec3 c[8] = {
        {min.x, min.y, min.z}, {max.x, min.y, min.z},
        {min.x, max.y, min.z}, {max.x, max.y, min.z},
        {min.x, min.y, max.z}, {max.x, min.y, max.z},
        {min.x, max.y, max.z}, {max.x, max.y, max.z}
    };
    AABB out;
    bool first = true;
    for (auto &p : c)
    {
        Vec3 tp = p.transform(m);
        if (first) { out.min = out.max = tp; first = false; }
        else out.expand(tp);
    }
    return out;
}

float AABB::intersectRay(const Ray &ray) const
{
    float tmin = -std::numeric_limits<float>::infinity();
    float tmax = std::numeric_limits<float>::infinity();

    auto axis = [&](float o, float d, float mn, float mx)
    {
        if (std::abs(d) < 1e-12f) { if (o < mn || o > mx) return false; return true; }
        float t1 = (mn - o) / d;
        float t2 = (mx - o) / d;
        if (t1 > t2) std::swap(t1, t2);
        tmin = std::max(tmin, t1);
        tmax = std::min(tmax, t2);
        return tmax >= tmin;
    };

    if (!axis(ray.origin.x, ray.dir.x, min.x, max.x)) return -1.0f;
    if (!axis(ray.origin.y, ray.dir.y, min.y, max.y)) return -1.0f;
    if (!axis(ray.origin.z, ray.dir.z, min.z, max.z)) return -1.0f;

    if (tmax < 0.0f) return -1.0f;
    return tmin >= 0.0f ? tmin : 0.0f;
}

// ---- Frustum ------------------------------------------------------------
Frustum Frustum::fromViewProjection(const Mat4 &vp)
{
    Frustum f;
    // Element at row r, col c (column-major storage) = vp.at(c, r).
    auto row = [&](int r, int c) { return vp.at(c, r); };

    auto makePlane = [&](int idx, float x, float y, float z, float d)
    {
        float len = std::sqrt(x * x + y * y + z * z);
        if (len < 1e-12f) { f.planes[idx].n = Vec3(0, 0, 1); f.planes[idx].d = 0; return; }
        f.planes[idx].n = Vec3(x / len, y / len, z / len);
        f.planes[idx].d = d / len;
    };

    // left   = row3 + row0   (clip.x + clip.w >= 0)
    // right  = row3 - row0   (clip.w - clip.x >= 0)
    // bottom = row3 + row1
    // top    = row3 - row1
    // near   = row3 + row2
    // far    = row3 - row2
    auto addRow = [&](int idx, int a, int b)
    {
        makePlane(idx,
                  row(a, 0) + row(b, 0), row(a, 1) + row(b, 1),
                  row(a, 2) + row(b, 2), row(a, 3) + row(b, 3));
    };
    auto subRow = [&](int idx, int a, int b)
    {
        makePlane(idx,
                  row(a, 0) - row(b, 0), row(a, 1) - row(b, 1),
                  row(a, 2) - row(b, 2), row(a, 3) - row(b, 3));
    };

    addRow(0, 3, 0); // left
    subRow(1, 3, 0); // right
    addRow(2, 3, 1); // bottom
    subRow(3, 3, 1); // top
    addRow(4, 3, 2); // near
    subRow(5, 3, 2); // far
    return f;
}

Frustum::Result Frustum::intersects(const AABB &box) const
{
    int inside = 0;
    for (const auto &pl : planes)
    {
        // p-vertex (the corner most in the direction of the normal).
        Vec3 p = box.min;
        if (pl.n.x >= 0) p.x = box.max.x;
        if (pl.n.y >= 0) p.y = box.max.y;
        if (pl.n.z >= 0) p.z = box.max.z;
        if (pl.n.dot(p) + pl.d < 0.0f) return Result::OUTSIDE;

        // n-vertex (most against the normal).
        Vec3 n = box.max;
        if (pl.n.x >= 0) n.x = box.min.x;
        if (pl.n.y >= 0) n.y = box.min.y;
        if (pl.n.z >= 0) n.z = box.min.z;
        if (pl.n.dot(n) + pl.d < 0.0f) ++inside;
    }
    if (inside == 6) return Result::INSIDE;
    return Result::INTERSECT;
}

Frustum::Result Frustum::contains(const Vec3 &p) const
{
    for (const auto &pl : planes)
        if (pl.n.dot(p) + pl.d < 0.0f) return Result::OUTSIDE;
    return Result::INSIDE;
}

bool Frustum::intersectsSphere(const Vec3 &c, float r) const
{
    for (const auto &pl : planes)
    {
        float dist = pl.n.dot(c) + pl.d;
        if (dist < -r) return false;
    }
    return true;
}

} // namespace math
} // namespace love3d
