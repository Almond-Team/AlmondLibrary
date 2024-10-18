#include <alpch.h>
#include "AnimationGraphAsset.h"

#include "AnimationGraphEditorTypes.h"
#include "Almond/Animation/AnimationGraphFactory.h"
#include "Almond/Asset/AssetManager.h"
#include "Almond/Utils/ContainerUtils.h"

namespace AG = Almond::AnimationGraph;

namespace Almond
{
    AssetHandle AnimationGraphAsset::GetSkeletonHandle() const
    {
        return m_SkeletonHandle;
    }


    std::vector<AssetHandle> AnimationGraphAsset::GetAnimationHandles() const
    {
        std::vector<AssetHandle> animationHandles;

        // TODO (0x): this doesn't belong here, but I don't want to pull in AnimationGraphEditorModel.
        auto isPinLinked = [this](UUID id)
        {
            if (!id) return false;

            for (const auto &links : m_Links | std::views::values)
            {
                for (const auto& link : links)
                {
                    if (link.StartPinID == id || link.EndPinID == id) return true;
                }
            }

            return false;
        };

        auto appendAnimationAsset = [&animationHandles](const choc::value::ValueView& value)
        {
            AssetHandle assetHandle = Utils::GetAssetHandleFromValue(value);
            if (assetHandle != 0)
            {
                Utils::AppendIfNotPresent(animationHandles, assetHandle);
            }
        };

        for (const auto& [subGraphId, nodes] : m_Nodes)
        {
            for (const auto& node : nodes)
            {
                for (const auto& input : node->Inputs)
                {
                    if (input->GetType() != AG::Types::EPinType::AnimationAsset || isPinLinked(input->ID))
                        continue;

                    appendAnimationAsset(input->Value);
                }
            }
        }

        for (const auto& inputName : Inputs.GetNames())
        {
            choc::value::ValueView value = Inputs.GetValue(inputName);
            const bool isArray = value.isArray();

            if (isArray && Utils::IsAssetHandle<AssetType::Animation>(value[0]))
            {
                for (const auto& animation : value)
                {
                    appendAnimationAsset(animation);
                }
            }
            else if (Utils::IsAssetHandle<AssetType::Animation>(value))
            {
                appendAnimationAsset(value);
            }
        }

        for (const auto& localVariableName : LocalVariables.GetNames())
        {
            choc::value::Value value = LocalVariables.GetValue(localVariableName);
            const bool isArray = value.isArray();

            if (isArray && Utils::IsAssetHandle<AssetType::Animation>(value[0]))
            {
                for (const auto& animation : value)
                {
                    appendAnimationAsset(animation);
                }
            }
            else if (Utils::IsAssetHandle<AssetType::Animation>(value))
            {
                appendAnimationAsset(value);
            }
        }

        return animationHandles;
    }


    Ref<AnimationGraph::AnimationGraph> AnimationGraphAsset::CreateInstance() const
    {
        Ref<AnimationGraph::AnimationGraph> instance;
        if (Prototype)
        {
            instance = AnimationGraph::CreateInstance(*Prototype);
            if (instance)
            {
                instance->Init();
            }
        }
        return instance;
    }

    void AnimationGraphAsset::RegisterDependencies()
    {
        AssetManager::DeregisterDependencies(Handle);
        AssetManager::RegisterDependency(m_SkeletonHandle, Handle);
        for (const auto &nodes : m_Nodes | std::views::values)
        {
            for (const auto& node : nodes)
            {
                for (const auto& pin : node->Inputs)
                {
                    if (Utils::IsAssetHandle(pin->Value))
                    {
                        AssetHandle handle = Utils::GetAssetHandleFromValue(pin->Value);
                        AssetManager::RegisterDependency(handle, Handle);
                    }
                }
            }
        }
    }
}
