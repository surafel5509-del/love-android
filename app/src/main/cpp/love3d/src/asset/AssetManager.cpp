// LOVE3D — asset manager.
// Zlib license.
#include "love3d/asset/AssetManager.h"

namespace love3d
{

AssetHandle::AssetHandle(std::shared_ptr<Asset> asset) : asset_(std::move(asset)) {}

const std::string &AssetHandle::path() const
{
    static const std::string empty;
    return asset_ ? asset_->path : empty;
}
AssetType AssetHandle::type() const { return asset_ ? asset_->type : AssetType::UNKNOWN; }
AssetState AssetHandle::state() const { return asset_ ? asset_->state : AssetState::UNLOADED; }
std::shared_ptr<void> AssetHandle::data() const { return asset_ ? asset_->data : nullptr; }

AssetManager::AssetManager() = default;

void AssetManager::setLoader(AssetType type, LoaderFn loader)
{
    loaders_[type] = std::move(loader);
}

AssetHandle AssetManager::registerAsset(const std::string &path, AssetType type)
{
    auto a = findOrCreate(path);
    a->type = type;
    return AssetHandle(a);
}

std::shared_ptr<Asset> AssetManager::findOrCreate(const std::string &path)
{
    auto it = assets_.find(path);
    if (it != assets_.end())
        return it->second;
    auto a = std::make_shared<Asset>();
    a->path = path;
    assets_[path] = a;
    return a;
}

AssetHandle AssetManager::acquire(const std::string &path)
{
    auto a = findOrCreate(path);
    if (a->state == AssetState::UNLOADED)
    {
        a->state = AssetState::LOADING;
        auto it = loaders_.find(a->type);
        if (it != loaders_.end() && it->second(*a))
            a->state = AssetState::LOADED;
        else
        {
            a->state = AssetState::FAILED;
            a->error = "no loader or loader failed";
        }
    }
    ++a->refCount;
    return AssetHandle(a);
}

void AssetManager::release(const AssetHandle &handle)
{
    auto a = handle.getAsset();
    if (!a)
        return;
    if (a->refCount > 0)
        --a->refCount;
}

bool AssetManager::load(const std::string &path)
{
    auto a = findOrCreate(path);
    if (a->state == AssetState::LOADED)
        return true;
    a->state = AssetState::LOADING;
    auto it = loaders_.find(a->type);
    if (it != loaders_.end() && it->second(*a))
    {
        a->state = AssetState::LOADED;
        return true;
    }
    a->state = AssetState::FAILED;
    a->error = "load failed";
    return false;
}

size_t AssetManager::evictUnused()
{
    size_t evicted = 0;
    for (auto it = assets_.begin(); it != assets_.end();)
    {
        if (it->second->refCount == 0)
        {
            it = assets_.erase(it);
            ++evicted;
        }
        else
            ++it;
    }
    return evicted;
}

size_t AssetManager::loadedCount() const
{
    size_t n = 0;
    for (const auto &kv : assets_)
        if (kv.second->state == AssetState::LOADED)
            ++n;
    return n;
}

AssetHandle AssetManager::find(const std::string &path) const
{
    auto it = assets_.find(path);
    return it != assets_.end() ? AssetHandle(it->second) : AssetHandle();
}

std::vector<AssetManager::Summary> AssetManager::summarize() const
{
    std::vector<Summary> out;
    out.reserve(assets_.size());
    for (const auto &kv : assets_)
    {
        Summary s;
        s.path = kv.second->path;
        s.type = kv.second->type;
        s.state = kv.second->state;
        s.refCount = kv.second->refCount;
        out.push_back(s);
    }
    return out;
}

} // namespace love3d
