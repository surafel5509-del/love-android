// LOVE3D — tests for the asset manager.
// Zlib license.
#include "test_framework.h"
#include "love3d/asset/AssetManager.h"

using namespace love3d;

TEST(asset_register_and_acquire)
{
    AssetManager mgr;
    auto handle = mgr.registerAsset("meshes/cube.glb", AssetType::MESH);
    CHECK(handle.valid());
    CHECK_EQ(handle.type(), AssetType::MESH);
    CHECK_EQ(handle.state(), AssetState::UNLOADED);

    // Without a loader, acquire marks it FAILED.
    auto acquired = mgr.acquire("meshes/cube.glb");
    CHECK_EQ(acquired.state(), AssetState::FAILED);
}

TEST(asset_loader_populates_data)
{
    AssetManager mgr;
    mgr.registerAsset("textures/wood.png", AssetType::TEXTURE);
    mgr.setLoader(AssetType::TEXTURE, [](Asset &a) {
        a.data = std::make_shared<int>(42);
        return true;
    });

    auto h = mgr.acquire("textures/wood.png");
    CHECK_EQ(h.state(), AssetState::LOADED);
    auto data = h.as<int>();
    CHECK(data && *data == 42);
}

TEST(asset_ref_counting)
{
    AssetManager mgr;
    mgr.registerAsset("m.glb", AssetType::MESH);
    mgr.setLoader(AssetType::MESH, [](Asset &a) { a.data = std::make_shared<int>(1); return true; });

    auto h1 = mgr.acquire("m.glb");
    CHECK_EQ(h1.getAsset()->refCount, 1);
    auto h2 = mgr.acquire("m.glb");
    CHECK_EQ(h2.getAsset()->refCount, 2);

    mgr.release(h1);
    CHECK_EQ(h2.getAsset()->refCount, 1);
    mgr.release(h2);
    CHECK_EQ(h2.getAsset()->refCount, 0);
}

TEST(asset_evict_unused)
{
    AssetManager mgr;
    mgr.registerAsset("a.glb", AssetType::MESH);
    mgr.registerAsset("b.glb", AssetType::MESH);
    mgr.setLoader(AssetType::MESH, [](Asset &a) { a.data = std::make_shared<int>(0); return true; });

    auto h = mgr.acquire("a.glb"); // a has refCount 1, b has 0
    size_t evicted = mgr.evictUnused();
    CHECK_EQ(evicted, (size_t)1);
    CHECK(mgr.find("b.glb").valid() == false);
    CHECK(mgr.find("a.glb").valid());
    mgr.release(h);
}

TEST(asset_load_forces_load)
{
    AssetManager mgr;
    mgr.registerAsset("x.glb", AssetType::MESH);
    mgr.setLoader(AssetType::MESH, [](Asset &a) { a.data = std::make_shared<int>(7); return true; });

    CHECK(mgr.load("x.glb"));
    CHECK_EQ(mgr.find("x.glb").state(), AssetState::LOADED);
    // Loading again is idempotent.
    CHECK(mgr.load("x.glb"));
}

TEST(asset_summary)
{
    AssetManager mgr;
    mgr.registerAsset("s1.glb", AssetType::MESH);
    mgr.registerAsset("s2.png", AssetType::TEXTURE);
    auto sum = mgr.summarize();
    CHECK_EQ(sum.size(), (size_t)2);
}
