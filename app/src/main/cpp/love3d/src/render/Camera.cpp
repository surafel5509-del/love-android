// LOVE3D — Camera implementation.
// Zlib license.
#include "love3d/render/Camera.h"

namespace love3d
{

Camera::Camera() = default;

void Camera::setPerspective(float fovYRad, float aspect, float near, float far)
{
    type = Type::PERSPECTIVE;
    fovY = fovYRad;
    aspect = aspect;
    near = near;
    far = far;
}

void Camera::setOrthographic(float left, float right, float bottom, float top, float near, float far)
{
    type = Type::ORTHOGRAPHIC;
    orthoLeft = left;
    orthoRight = right;
    orthoBottom = bottom;
    orthoTop = top;
    near = near;
    far = far;
}

void Camera::setPosition(const Vec3 &p)
{
    position = p;
}

void Camera::lookAt(const Vec3 &eye, const Vec3 &center, const Vec3 &up)
{
    position = eye;
    target = center;
    this->up = up;
}

Mat4 Camera::getViewMatrix() const
{
    return Mat4::lookAt(position, target, up);
}

Mat4 Camera::getProjectionMatrix() const
{
    if (type == Type::PERSPECTIVE)
        return Mat4::perspective(fovY, aspect, near, far);
    return Mat4::ortho(orthoLeft, orthoRight, orthoBottom, orthoTop, near, far);
}

void Camera::update()
{
    view = getViewMatrix();
    projection = getProjectionMatrix();
    viewProjection = projection * view;
    frustum = Frustum::fromViewProjection(viewProjection);
}

} // namespace love3d
