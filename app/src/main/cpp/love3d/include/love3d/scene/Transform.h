// LOVE3D — 3D transform (position, rotation, scale) with local/world matrices.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

namespace love3d
{

class Transform
{
public:
    Transform();
    Transform(const Vec3 &position);

    const Vec3 &getPosition() const { return position; }
    void setPosition(const Vec3 &p) { position = p; markDirty(); }
    void setPosition(float x, float y, float z) { position = Vec3(x, y, z); markDirty(); }

    const Quat &getRotation() const { return rotation; }
    void setRotation(const Quat &q) { rotation = q.normalized(); markDirty(); }
    void setRotationEuler(float xRad, float yRad, float zRad) { rotation = Quat::fromEuler(xRad, yRad, zRad); markDirty(); }
    void rotate(const Quat &delta) { rotation = (delta * rotation).normalized(); markDirty(); }

    const Vec3 &getScale() const { return scale; }
    void setScale(const Vec3 &s) { scale = s; markDirty(); }
    void setScale(float x, float y, float z) { scale = Vec3(x, y, z); markDirty(); }

    // Local matrix (T * R * S), column-major. Recomputes on demand if dirty.
    const Mat4 &getLocalMatrix() const;
    // World matrix (parent world * local).
    const Mat4 &getWorldMatrix() const { return worldMatrix; }
    void setWorldMatrix(const Mat4 &m) { worldMatrix = m; }

    void markDirty() { localDirty = true; }
    bool isDirty() const { return localDirty; }

    // Recompute the local matrix from T/R/S.
    void updateLocalMatrix();

    // Combine with a parent world matrix to produce the world matrix.
    void updateWorldMatrix(const Mat4 &parentWorld);

    Vec3 getRight() const;
    Vec3 getUp() const;
    Vec3 getForward() const;

private:
    Vec3 position{0, 0, 0};
    Quat rotation{0, 0, 0, 1};
    Vec3 scale{1, 1, 1};
    mutable Mat4 localMatrix = Mat4::identity();
    Mat4 worldMatrix = Mat4::identity();
    mutable bool localDirty = true;
};

} // namespace love3d
