// LOVE3D — tests for skeletal animation.
// Zlib license.
#include "test_framework.h"
#include "love3d/anim/Animation.h"

using namespace love3d;

static Skeleton makeTwoBoneSkeleton()
{
    Skeleton sk;
    Bone root;
    root.name = "root";
    root.translation = Vec3(0, 0, 0);
    sk.addBone(root);

    Bone child;
    child.name = "child";
    child.parent = 0;
    child.translation = Vec3(1, 0, 0);
    sk.addBone(child);
    return sk;
}

TEST(anim_skeleton_local_matrices)
{
    auto sk = makeTwoBoneSkeleton();
    sk.updateLocalMatrices();
    CHECK_NEAR(sk.getBone(0).local.getTranslation().x, 0.0f, 1e-4);
    CHECK_NEAR(sk.getBone(1).local.getTranslation().x, 1.0f, 1e-4);
}

TEST(anim_skeleton_world_matrices)
{
    auto sk = makeTwoBoneSkeleton();
    sk.updateLocalMatrices();
    auto world = sk.computeWorldMatrices();
    CHECK_EQ(world.size(), (size_t)2);
    CHECK_NEAR(world[0].getTranslation().x, 0.0f, 1e-4);
    // Child world = root * child-local => translation (1,0,0)
    CHECK_NEAR(world[1].getTranslation().x, 1.0f, 1e-4);
}

TEST(anim_skeleton_skin_matrices_identity_at_bind)
{
    auto sk = makeTwoBoneSkeleton();
    // inverseBind defaults to identity, so skin = world.
    sk.updateLocalMatrices();
    auto skin = sk.computeSkinMatrices();
    auto world = sk.computeWorldMatrices();
    for (size_t i = 0; i < skin.size(); ++i)
    {
        // skin = world * identity = world
        CHECK_NEAR(skin[i].getTranslation().x, world[i].getTranslation().x, 1e-4);
    }
}

TEST(anim_clip_sample_translation)
{
    AnimationClip clip;
    clip.name = "wave";
    clip.duration = 1.0f;

    BoneTrack track;
    track.boneIndex = 0;
    track.keys = {
        {0.0f, Vec3(0, 0, 0), Quat::identity(), Vec3(1, 1, 1)},
        {1.0f, Vec3(2, 0, 0), Quat::identity(), Vec3(1, 1, 1)},
    };
    clip.tracks.push_back(track);

    std::vector<Bone> bones(1);
    bones[0].translation = Vec3(0, 0, 0);
    bones[0].scale = Vec3(1, 1, 1);

    clip.sample(0.5f, bones);
    CHECK_NEAR(bones[0].translation.x, 1.0f, 1e-3);
}

TEST(anim_clip_apply_modifies_skeleton)
{
    auto sk = makeTwoBoneSkeleton();

    AnimationClip clip;
    clip.name = "move";
    clip.duration = 1.0f;
    clip.loop = false;
    BoneTrack track;
    track.boneIndex = 0;
    track.keys = {
        {0.0f, Vec3(0, 0, 0), Quat::identity(), Vec3(1, 1, 1)},
        {1.0f, Vec3(5, 0, 0), Quat::identity(), Vec3(1, 1, 1)},
    };
    clip.tracks.push_back(track);

    sk.applyClip(clip, 0.0f);
    CHECK_NEAR(sk.getBone(0).translation.x, 0.0f, 1e-3);
    sk.applyClip(clip, 1.0f);
    CHECK_NEAR(sk.getBone(0).translation.x, 5.0f, 1e-3);
}

TEST(anim_clip_loop_wraps_time)
{
    auto sk = makeTwoBoneSkeleton();
    AnimationClip clip;
    clip.name = "loop";
    clip.duration = 2.0f;
    clip.loop = true;
    BoneTrack track;
    track.boneIndex = 0;
    track.keys = {
        {0.0f, Vec3(0, 0, 0), Quat::identity(), Vec3(1, 1, 1)},
        {2.0f, Vec3(10, 0, 0), Quat::identity(), Vec3(1, 1, 1)},
    };
    clip.tracks.push_back(track);

    // time 3.0 with duration 2.0 loops to 1.0 -> halfway => x=5
    sk.applyClip(clip, 3.0f);
    CHECK_NEAR(sk.getBone(0).translation.x, 5.0f, 1e-2);
}

TEST(anim_rotation_slerp)
{
    AnimationClip clip;
    clip.name = "rot";
    clip.duration = 1.0f;
    BoneTrack track;
    track.boneIndex = 0;
    track.keys = {
        {0.0f, Vec3(0, 0, 0), Quat::identity(), Vec3(1, 1, 1)},
        {1.0f, Vec3(0, 0, 0), Quat::fromAxisAngle(Vec3(0, 0, 1), PI), Vec3(1, 1, 1)},
    };
    clip.tracks.push_back(track);

    std::vector<Bone> bones(1);
    bones[0].rotation = Quat::identity();
    clip.sample(0.5f, bones);
    // Halfway rotation around Z by PI => rotation of PI/2 around Z.
    // Applying to (1,0,0) should yield (0,1,0).
    Vec3 v = bones[0].rotation.rotate(Vec3(1, 0, 0));
    CHECK_NEAR(v.x, 0.0f, 1e-3);
    CHECK_NEAR(v.y, 1.0f, 1e-3);
}
