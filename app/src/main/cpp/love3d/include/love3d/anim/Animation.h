// LOVE3D — skeletal animation.
//
// A skeleton is a tree of bones with local transforms. Animation clips store
// per-bone local transform keyframes (translation, rotation, scale) which are
// sampled over time and composited into the skeleton's world bone matrices.
// The final skinning matrix palette is what the GLES backend uploads.
// Zlib license.
#pragma once

#include "love3d/L3DTypes.h"

#include <cstdint>
#include <string>
#include <vector>

namespace love3d
{

// A single bone in the skeleton hierarchy.
struct Bone
{
    std::string name;
    int parent = -1;
    Vec3 translation{0, 0, 0};
    Quat rotation = Quat::identity();
    Vec3 scale{1, 1, 1};
    // Local matrix (translation * rotation * scale), recomputed by update.
    Mat4 local = Mat4::identity();
    // Inverse-bind matrix (bind pose). Used to transform vertices into
    // bone-local space during skinning.
    Mat4 inverseBind = Mat4::identity();
};

struct AnimationKey
{
    float time = 0.0f;
    Vec3 translation;
    Quat rotation;
    Vec3 scale;
};

// One animated track for a single bone.
struct BoneTrack
{
    int boneIndex = 0;
    std::vector<AnimationKey> keys;
};

struct AnimationClip
{
    std::string name;
    float duration = 0.0f;
    bool loop = true;
    std::vector<BoneTrack> tracks;

    // Sample the clip at time `t`, writing per-bone local transforms into
    // `out` (indexed by bone index). Missing tracks leave the bone unchanged.
    void sample(float t, std::vector<Bone> &out) const;
};

class Skeleton
{
public:
    Skeleton();

    void addBone(const Bone &b);
    int getBoneCount() const { return (int)bones_.size(); }
    Bone &getBone(int i) { return bones_[i]; }
    const Bone &getBone(int i) const { return bones_[i]; }
    const std::vector<Bone> &getBones() const { return bones_; }

    // Build local matrices from the stored per-bone TRS.
    void updateLocalMatrices();

    // Compute world bone matrices (parent * local). Returns a palette of
    // bone matrices for skinning.
    std::vector<Mat4> computeWorldMatrices() const;

    // Compute the skinning palette: worldBone * inverseBind.
    std::vector<Mat4> computeSkinMatrices() const;

    // Apply an animation clip at time `t` (modifies bone TRS), then recompute.
    void applyClip(const AnimationClip &clip, float t);

private:
    std::vector<Bone> bones_;
    int root_ = -1;
};

} // namespace love3d
