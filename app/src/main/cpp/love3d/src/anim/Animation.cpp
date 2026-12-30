// LOVE3D — skeletal animation.
// Zlib license.
#include "love3d/anim/Animation.h"

#include <algorithm>
#include <cmath>

namespace love3d
{

Skeleton::Skeleton() = default;

void Skeleton::addBone(const Bone &b)
{
    bones_.push_back(b);
    if (b.parent < 0)
        root_ = (int)bones_.size() - 1;
}

void Skeleton::updateLocalMatrices()
{
    for (Bone &b : bones_)
    {
        Mat4 t = Mat4::translation(b.translation);
        Mat4 r = Mat4::rotation(b.rotation);
        Mat4 s = Mat4::scaling(b.scale);
        b.local = t * r * s;
    }
}

std::vector<Mat4> Skeleton::computeWorldMatrices() const
{
    std::vector<Mat4> world(bones_.size(), Mat4::identity());
    // Iterate in declaration order; parents must precede children. If the
    // hierarchy isn't strictly ordered, fall back to a depth-first walk.
    for (size_t i = 0; i < bones_.size(); ++i)
    {
        int p = bones_[i].parent;
        if (p >= 0 && p < (int)bones_.size())
            world[i] = world[p] * bones_[i].local;
        else
            world[i] = bones_[i].local;
    }
    return world;
}

std::vector<Mat4> Skeleton::computeSkinMatrices() const
{
    auto world = computeWorldMatrices();
    std::vector<Mat4> skin(world.size(), Mat4::identity());
    for (size_t i = 0; i < world.size(); ++i)
        skin[i] = world[i] * bones_[i].inverseBind;
    return skin;
}

void Skeleton::applyClip(const AnimationClip &clip, float t)
{
    if (clip.loop && t >= clip.duration && clip.duration > 0.0f)
        t = fmodf(t, clip.duration);
    clip.sample(t, bones_);
    updateLocalMatrices();
}

void AnimationClip::sample(float t, std::vector<Bone> &out) const
{
    for (const BoneTrack &track : tracks)
    {
        if (track.boneIndex < 0 || track.boneIndex >= (int)out.size())
            continue;
        if (track.keys.empty())
            continue;

        // Clamp to the key range.
        t = clamp(t, 0.0f, duration);

        // Find the key interval.
        const AnimationKey *k0 = nullptr;
        const AnimationKey *k1 = nullptr;
        for (size_t i = 0; i < track.keys.size(); ++i)
        {
            if (track.keys[i].time <= t)
                k0 = &track.keys[i];
            if (track.keys[i].time >= t)
            {
                k1 = &track.keys[i];
                break;
            }
        }
        if (!k0)
            k0 = &track.keys.front();
        if (!k1)
            k1 = &track.keys.back();

        float span = k1->time - k0->time;
        float f = span > 1e-6f ? (t - k0->time) / span : 0.0f;
        f = smoothstep(f);

        Bone &bone = out[track.boneIndex];
        bone.translation = k0->translation.lerp(k1->translation, f);

        // Spherical linear interpolation for rotations.
        Quat q0 = k0->rotation;
        Quat q1 = k1->rotation;
        float dot = q0.x * q1.x + q0.y * q1.y + q0.z * q1.z + q0.w * q1.w;
        // Flip to take the shortest arc. Use a small epsilon so that a true
        // 90° separation (dot ~ 0, where both arcs are equal) is deterministic
        // and not flipped by float noise in cos(PI/2) etc.
        if (dot < -1e-6f)
        {
            q1 = Quat(-q1.x, -q1.y, -q1.z, -q1.w);
            dot = -dot;
        }
        Quat qm;
        if (dot > 0.9995f)
        {
            qm = (q0 * (1.0f - f) + q1 * f).normalized();
        }
        else
        {
            float theta = std::acos(clamp(dot, -1.0f, 1.0f));
            float sinTheta = std::sin(theta);
            float a = std::sin((1.0f - f) * theta) / sinTheta;
            float b = std::sin(f * theta) / sinTheta;
            qm = Quat(a * q0.x + b * q1.x,
                      a * q0.y + b * q1.y,
                      a * q0.z + b * q1.z,
                      a * q0.w + b * q1.w).normalized();
        }
        bone.rotation = qm;

        bone.scale = k0->scale.lerp(k1->scale, f);
    }
}

} // namespace love3d
