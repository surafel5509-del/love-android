// LOVE3D — convenience aliases that hoist the math types into the love3d
// namespace so engine code can use Vec3/Mat4/Quat unqualified.
// Zlib license.
#pragma once

#include "love3d/math/Math.h"

namespace love3d
{

using love3d::math::Vec2;
using love3d::math::Vec3;
using love3d::math::Vec4;
using love3d::math::Mat4;
using love3d::math::Quat;
using love3d::math::Ray;
using love3d::math::AABB;
using love3d::math::Frustum;
using love3d::math::Plane;

using love3d::math::PI;
using love3d::math::TWO_PI;
using love3d::math::HALF_PI;
using love3d::math::DEG_TO_RAD;
using love3d::math::RAD_TO_DEG;
using love3d::math::degToRad;
using love3d::math::radToDeg;
using love3d::math::clamp;
using love3d::math::lerp;
using love3d::math::smoothstep;

} // namespace love3d
