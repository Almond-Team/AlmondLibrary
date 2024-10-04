#pragma once

#include "Almond/Asset/Asset.h"
#include "Almond/Asset/AssetTypes.h"
#include "Almond/Core/Application.h"
#include "Almond/Library/Library.h"
#include "Almond/Utils/FileSystem.h"

#include <functional>
#include <unordered_map>
#include <vector>

// Asynchronous asset loading can be disabled by setting this to 0
// If you do this, then assets will not be automatically reloaded if/when they are changed by some external tool,
// and you will have to manually reload them via content browser panel.
#define ASYNC_ASSETS 1

namespace Almond
{
    class AssetManager
    {
    public:
        // Returns true if assetHandle could potentially be valid.
        static bool IsAssetHandleValid(const AssetHandle &assetHandle)
        {
            return Library::GetAssetManager()->IsAssetHandleValid(assetHandle);
        }

        // Returns true if the asset referred to by assetHandle is valid.
        // Note that this will attempt to load the asset if it is not already loaded.
        // An asset is invalid if any of the following are true:
        // - The asset handle is invalid
        // - The file referred to by asset meta data is missing
        // - The asset could not be loaded from file
        static bool IsAssetValid(AssetHandle assetHandle)
        {
            return Library::GetAssetManager()->IsAssetValid(assetHandle);
        }

        // Returns true if the asset referred to by assetHandle is missing.
        // Note that this checks for existence of file, but makes no attempt to load the asset from file
        // A memory-only asset cannot be missing.
        static bool IsAssetMissing(AssetHandle assetHandle)
        {
            return Library::GetAssetManager()->IsAssetMissing(assetHandle);
        }

        static bool IsMemoryAsset(AssetHandle handle) { return Library::GetAssetManager()->IsMemoryAsset(handle); }
        static bool IsPhysicalAsset(AssetHandle handle) { return Library::GetAssetManager()->IsPhysicalAsset(handle); }

        static bool ReloadData(const AssetHandle &assetHandle)
        {
            return Library::GetAssetManager()->ReloadData(assetHandle);
        }

        static bool EnsureCurrent(AssetHandle assetHandle)
        {
            return Library::GetAssetManager()->EnsureCurrent(assetHandle);
        }

        static bool EnsureAllLoadedCurrent() { return Library::GetAssetManager()->EnsureAllLoadedCurrent(); }

        static AssetType GetAssetType(const AssetHandle &assetHandle)
        {
            return Library::GetAssetManager()->GetAssetType(assetHandle);
        }

        static void SyncWithAssetThread() { return Library::GetAssetManager()->SyncWithAssetThread(); }

        static Ref<Asset> GetPlaceholderAsset(AssetType type);

        template <typename T>
        static Ref<T> GetAsset(AssetHandle assetHandle)
        {
            //static std::mutex mutex;
            //std::scoped_lock<std::mutex> lock(mutex);

            Ref<Asset> asset = Library::GetAssetManager()->GetAsset(assetHandle);
            return asset.As<T>();
        }

        template <typename T>
        static AsyncAssetResult<T> GetAssetAsync(AssetHandle assetHandle)
        {
#if ASYNC_ASSETS
            AsyncAssetResult<Asset> result = Library::GetAssetManager()->GetAssetAsync(assetHandle);
            return AsyncAssetResult<T>(result);
#else
            return { GetAsset<T>(assetHandle), true };
#endif
        }

        template <typename T>
        static std::unordered_set<AssetHandle> GetAllAssetsWithType()
        {
            return Library::GetAssetManager()->GetAllAssetsWithType(T::GetStaticType());
        }

        static const std::unordered_map<AssetHandle, Ref<Asset>> &GetLoadedAssets()
        {
            return Library::GetAssetManager()->GetLoadedAssets();
        }

        // Note (0x): The memory-only asset must be fully initialised before you AddMemoryOnlyAsset()
        //            Assets are not themselves thread-safe, but can potentially be accessed from multiple
        //            threads.  Thread safety therefore depends on the assets being immutable once they've been
        //            added to the asset manager.
        template <typename TAsset>
        static AssetHandle AddMemoryOnlyAsset(Ref<TAsset> asset)
        {
            static_assert(std::is_base_of_v<Asset, TAsset>,
                          "AddMemoryOnlyAsset only works for types derived from Asset");

            if (!asset->Handle)
            {
                asset->Handle = AssetHandle(); // NOTE(Yan): should handle generation happen here?
            }

            Library::GetAssetManager()->AddMemoryOnlyAsset(asset);
            return asset->Handle;
        }

        static Ref<Asset> GetMemoryAsset(const AssetHandle &handle)
        {
            return Library::GetAssetManager()->GetMemoryAsset(handle);
        }

        // handle is dependent on dependency.  e.g. handle could be a material, and dependency could be a texture that the material uses.
        static void RegisterDependency(const AssetHandle &dependency, const AssetHandle &handle)
        {
            return Library::GetAssetManager()->RegisterDependency(dependency, handle);
        }

        // remove dependency of handle on dependency
        static void DeregisterDependency(const AssetHandle& dependency, const AssetHandle &handle)
        {
            return Library::GetAssetManager()->DeregisterDependency(dependency, handle);
        }

        // remove all dependencies of handle
        static void DeregisterDependencies(const AssetHandle &handle)
        {
            return Library::GetAssetManager()->DeregisterDependencies(handle);
        }

        static void RemoveAsset(const AssetHandle &handle)
        {
            Library::GetAssetManager()->RemoveAsset(handle);
        }
    };
}
