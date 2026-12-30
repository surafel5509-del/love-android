// LOVE3D — asset management.
//
// A lightweight, typed asset registry with reference counting and lazy loading
// hooks. Assets are identified by path; the manager tracks load state and
// lifetime so the editor and runtime can evict unused assets under memory
// pressure.
// Zlib license.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace love3d
{

enum class AssetType
{
    UNKNOWN,
    MESH,
    MATERIAL,
    TEXTURE,
    GLTF,
    SCRIPT,
    SCENE,
};

enum class AssetState
{
    UNLOADED,
    LOADING,
    LOADED,
    FAILED,
};

struct Asset
{
    std::string path;
    AssetType type = AssetType::UNKNOWN;
    AssetState state = AssetState::UNLOADED;
    int refCount = 0;
    std::shared_ptr<void> data; // type-erased payload
    std::string error;
};

// Type-erased asset handle. Holds a shared reference to the internal Asset so
// the payload stays alive as long as any handle references it.
class AssetHandle
{
public:
    AssetHandle() = default;
    AssetHandle(std::shared_ptr<Asset> asset);

    bool valid() const { return asset_ != nullptr; }
    const std::string &path() const;
    AssetType type() const;
    AssetState state() const;
    std::shared_ptr<void> data() const;
    std::shared_ptr<Asset> getAsset() const { return asset_; }

    template <typename T>
    std::shared_ptr<T> as() const
    {
        return std::static_pointer_cast<T>(asset_->data);
    }

private:
    std::shared_ptr<Asset> asset_;
};

class AssetManager
{
public:
    AssetManager();

    // Register an asset type loader callback. The loader is invoked lazily on
    // first request and should populate `asset->data`.
    using LoaderFn = std::function<bool(Asset &)>;
    void setLoader(AssetType type, LoaderFn loader);

    // Register an asset (does not load it immediately).
    AssetHandle registerAsset(const std::string &path, AssetType type);

    // Request an asset. Increments ref count; triggers the loader on first use.
    AssetHandle acquire(const std::string &path);

    // Release a reference. When the ref count drops to zero the asset becomes
    // eligible for eviction.
    void release(const AssetHandle &handle);

    // Force-load an asset (calls the loader immediately).
    bool load(const std::string &path);

    // Evict all assets with ref count == 0. Returns the number evicted.
    size_t evictUnused();

    size_t count() const { return assets_.size(); }
    size_t loadedCount() const;
    AssetHandle find(const std::string &path) const;

    // Introspection for the editor's asset browser.
    struct Summary
    {
        std::string path;
        AssetType type;
        AssetState state;
        int refCount;
    };
    std::vector<Summary> summarize() const;

private:
    std::shared_ptr<Asset> findOrCreate(const std::string &path);

    std::unordered_map<std::string, std::shared_ptr<Asset>> assets_;
    std::unordered_map<AssetType, LoaderFn> loaders_;
};

} // namespace love3d
