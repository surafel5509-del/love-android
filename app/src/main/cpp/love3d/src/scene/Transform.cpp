// LOVE3D — Transform implementation.
// Zlib license.
#include "love3d/scene/Transform.h"

namespace love3d
{

Transform::Transform() = default;

Transform::Transform(const Vec3 &position) : position(position)
{
    markDirty();
}

void Transform::updateLocalMatrix()
{
    localDirty = true;
    getLocalMatrix(); // forces recompute
}

void Transform::updateWorldMatrix(const Mat4 &parentWorld)
{
    updateLocalMatrix();
    worldMatrix = parentWorld * localMatrix;
}

const Mat4 &Transform::getLocalMatrix() const
{
    if (localDirty)
    {
        localMatrix = Mat4::translation(position)
                    * Mat4::rotation(rotation)
                    * Mat4::scaling(scale);
        localDirty = false;
    }
    return localMatrix;
}

Vec3 Transform::getRight() const
{
    return rotation.rotate(Vec3::unitX());
}

Vec3 Transform::getUp() const
{
    return rotation.rotate(Vec3::unitY());
}

Vec3 Transform::getForward() const
{
    return rotation.rotate(Vec3(0, 0, -1));
}

} // namespace love3d
