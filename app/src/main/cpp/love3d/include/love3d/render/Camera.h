// LOVE3D — 3D camera.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

namespace love3d
{

class Camera
{
public:
    enum class Type { PERSPECTIVE, ORTHOGRAPHIC };

    Camera();

    Type type = Type::PERSPECTIVE;

    // Transform.
    Vec3 position{0, 0, 0};
    Vec3 target{0, 0, -1};
    Vec3 up{0, 1, 0};

    // Perspective parameters.
    float fovY = HALF_PI;   // vertical field of view (radians)
    float aspect = 1.0f;
    float near = 0.1f;
    float far = 1000.0f;

    // Orthographic parameters (used when type == ORTHOGRAPHIC).
    float orthoLeft = -1.0f, orthoRight = 1.0f;
    float orthoBottom = -1.0f, orthoTop = 1.0f;

    // Matrices (recomputed by update()).
    Mat4 view = Mat4::identity();
    Mat4 projection = Mat4::identity();
    Mat4 viewProjection = Mat4::identity();
    Frustum frustum;

    void setPerspective(float fovYRad, float aspect, float near, float far);
    void setOrthographic(float left, float right, float bottom, float top, float near, float far);
    void setPosition(const Vec3 &p);
    void lookAt(const Vec3 &eye, const Vec3 &center, const Vec3 &up);

    // Recompute view/projection/frustum from current parameters.
    void update();

    // Compute a view matrix toward `center` from the current position.
    Mat4 getViewMatrix() const;
    Mat4 getProjectionMatrix() const;
};

} // namespace love3d
