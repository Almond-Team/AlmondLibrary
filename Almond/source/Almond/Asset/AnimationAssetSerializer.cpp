#include "alpch.h"
#include "AnimationAssetSerializer.h"

#include <ranges>

#include "GraphSerializer.h"
#include "Almond/Animation/Animation.h"
#include "Almond/Animation/AnimationGraph.h"
#include "Almond/Animation/Skeleton.h"
#include "Almond/Asset/AssetManager.h"
#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphAsset.h"            // }- TODO (0x): separate editor from runtime



#include "Almond/Editor/NodeGraphEditor/AnimationGraph/AnimationGraphNodeEditorModel.h"  // }
#include "Almond/Renderer/Mesh.h"
#include "Almond/Serialization/FileStream.h"
#include "Almond/Utils/SerializationMacros.h"
#include "Almond/Utils/YAMLSerializationHelpers.h"

#include <choc/text/choc_JSON.h>
#include <yaml-cpp/yaml.h>

namespace AG = Almond::AnimationGraph;


namespace Almond
{
    std::string GetYAML(const AssetMetadata& metadata)
    {
        auto filepath = Library::GetActiveAssetDirectory() / metadata.FilePath;
        std::ifstream stream(filepath);
        AL_CORE_ASSERT(stream);
        std::stringstream strStream;
        strStream << stream.rdbuf();
        return strStream.str();
    }
    
    //////////////////////////////////////////////////////////////////////////////////
    // SkeletonAssetSerializer
    //////////////////////////////////////////////////////////////////////////////////
    
    std::string SerializeToYAML(Ref<SkeletonAsset> skeleton)
    {
        YAML::Emitter out;
        out << YAML::BeginMap;
        {
            out << YAML::Key << "Skeleton" << YAML::Value;
            out << YAML::BeginMap;
            {
                out << YAML::Key << "MeshSource" << YAML::Value << skeleton->GetMeshSource();
            }
            out << YAML::EndMap;
        }
        out << YAML::EndMap;

        return std::string(out.c_str());
    }

    void SkeletonAssetSerializer::RegisterDependenciesFromYAML(const std::string& yamlString, const AssetHandle& handle) const
    {
        AssetManager::DeregisterDependencies(handle);
        YAML::Node data = YAML::Load(yamlString);
        AssetHandle meshSourceHandle = 0;
        if (auto rootNode = data["Skeleton"]; rootNode)
        {
            meshSourceHandle = rootNode["MeshSource"].as<uint64_t>(0);
        }
        // must always register something, even if it is 0
        AssetManager::RegisterDependency(meshSourceHandle, handle);
    }

    bool DeserializeFromYAML(const std::string& yamlString, Ref<SkeletonAsset>& skeleton)
    {
        YAML::Node data = YAML::Load(yamlString);
        if (!data["Skeleton"])
            return false;

        YAML::Node rootNode = data["Skeleton"];
        if (!rootNode["MeshSource"])
            return false;

        AssetHandle meshSourceHandle = 0;
        meshSourceHandle = rootNode["MeshSource"].as<uint64_t>(meshSourceHandle);

        if (!AssetManager::IsAssetHandleValid(meshSourceHandle))
            return false;

        skeleton = Ref<SkeletonAsset>::Create(meshSourceHandle);
        return true;
    }


    void SkeletonAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
    {
        Ref<SkeletonAsset> skeleton = asset.As<SkeletonAsset>();

        std::ofstream fout(Library::GetEditorAssetManager()->GetFileSystemPath(metadata));
        AL_CORE_VERIFY(fout.good());
        std::string yamlString = SerializeToYAML(skeleton);
        fout << yamlString;
    }


    bool SkeletonAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
    {
        Ref<SkeletonAsset> skeleton;
        bool result = DeserializeFromYAML(GetYAML(metadata), skeleton);
        if (!result)
            return false;

        asset = skeleton;
        asset->Handle = metadata.Handle;
        return true;
    }

    void SkeletonAssetSerializer::RegisterDependencies(const AssetMetadata& metadata) const
    {
        std::string yamlString = GetYAML(metadata);
        RegisterDependenciesFromYAML(yamlString, metadata.Handle);
    }

    bool SkeletonAssetSerializer::SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                                       AssetSerializationInfo& outInfo) const
    {
        Ref<SkeletonAsset> skeleton = AssetManager::GetAsset<SkeletonAsset>(handle);
        std::string yamlString = SerializeToYAML(skeleton);

        outInfo.Offset = stream.GetStreamPosition();
        stream.WriteString(yamlString);
        outInfo.Size = stream.GetStreamPosition() - outInfo.Offset;
        return true;
    }


    Ref<Asset> SkeletonAssetSerializer::DeserializeFromAssetPack(FileStreamReader& stream,
                                                                 const AssetPackFile::AssetInfo& assetInfo) const
    {
        stream.SetStreamPosition(assetInfo.PackedOffset);
        std::string yamlString;
        stream.ReadString(yamlString);

        Ref<SkeletonAsset> skeletonAsset;
        bool result = DeserializeFromYAML(yamlString, skeletonAsset);
        if (!result)
            return nullptr;

        return skeletonAsset;
    }


    //////////////////////////////////////////////////////////////////////////////////
    // AnimationAssetSerializer
    //////////////////////////////////////////////////////////////////////////////////

    std::string SerializeToYAML(Ref<AnimationAsset> animationAsset)
    {
        YAML::Emitter out;
        out << YAML::BeginMap;
        {
            out << YAML::Key << "Animation" << YAML::Value;
            out << YAML::BeginMap;
            {
                out << YAML::Key << "AnimationSource" << YAML::Value << animationAsset->GetAnimationSource();
                out << YAML::Key << "SkeletonSource" << YAML::Value << animationAsset->GetSkeletonSource();
                out << YAML::Key << "AnimationName" << YAML::Value << animationAsset->GetAnimationName();
                out << YAML::Key << "ExtractRootMotion" << YAML::Value << animationAsset->ExtractRootMotion();
                out << YAML::Key << "RootBoneIndex" << YAML::Value << animationAsset->RootBoneIndex();
                out << YAML::Key << "RootTranslationMask" << YAML::Value << animationAsset->GetRootTranslationMask();
                out << YAML::Key << "RootRotationMask" << YAML::Value << animationAsset->GetRootRotationMask();
                out << YAML::Key << "DiscardRootMotion" << YAML::Value << animationAsset->DiscardRootMotion();
            }
            out << YAML::EndMap;
        }
        out << YAML::EndMap;

        return std::string(out.c_str());
    }

    void AnimationAssetSerializer::RegisterDependenciesFromYAML(const std::string& yamlString, const AssetHandle& handle) const
    {
        AssetManager::DeregisterDependencies(handle);
        YAML::Node data = YAML::Load(yamlString);
        AssetHandle meshSourceHandle = 0;
        AssetHandle skeletonHandle = 0;
        AssetHandle animationHandle = 0;
        if (auto rootNode = data["Animation"]; rootNode)
        {
            meshSourceHandle = rootNode["MeshSource"].as<uint64_t>(0);
            skeletonHandle = rootNode["SkeletonSource"].as<uint64_t>(0);
            animationHandle = rootNode["AnimationSource"].as<uint64_t>(0);
        }
        // must always register something, even if it is 0
        AssetManager::RegisterDependency(meshSourceHandle, handle);
        AssetManager::RegisterDependency(skeletonHandle, handle);
        AssetManager::RegisterDependency(animationHandle, handle);
    }

    bool DeserializeFromYAML(const std::string& yamlString, Ref<AnimationAsset>& animationAsset)
    {
        YAML::Node data = YAML::Load(yamlString);
        if (!data["Animation"])
            return false;

        YAML::Node rootNode = data["Animation"];
        if (!rootNode["MeshSource"] && (!rootNode["AnimationSource"] || !rootNode["SkeletonSource"]))
            return false;

        AssetHandle animationHandle = 0;
        AssetHandle skeletonHandle = 0;
        if (rootNode["MeshSource"])
        {
            animationHandle = rootNode["MeshSource"].as<uint64_t>(animationHandle);
            skeletonHandle = animationHandle;
        }
        else
        {
            animationHandle = rootNode["AnimationSource"].as<uint64_t>(animationHandle);
            skeletonHandle = rootNode["SkeletonSource"].as<uint64_t>(skeletonHandle);
        }

        Ref<MeshSource> animationSource = AssetManager::GetAsset<MeshSource>(animationHandle);
        Ref<MeshSource> skeletonSource = AssetManager::GetAsset<MeshSource>(skeletonHandle);

        if (!animationSource || !skeletonSource)
            return false;

        auto sourceAnimationNames = animationSource->GetAnimationNames();
        auto animationName = rootNode["AnimationName"].as<std::string>("");
        if (animationName.empty())
        {
            if (uint32_t animationIndex = rootNode["AnimationIndex"].as<uint32_t>(~0); animationIndex != ~0)
            {
                if (animationIndex < sourceAnimationNames.size())
                    animationName = sourceAnimationNames[animationIndex];
            }
        }
        if (animationName.empty())
            return false;

        bool extractRootMotion = false;
        glm::vec3 rootRotationMask = glm::zero<glm::vec3>();
        glm::vec3 rootTranslationMask = glm::zero<glm::vec3>();
        if (rootNode["FilterRootMotion"])
        {
            // This is an old version of the asset.
            extractRootMotion = rootNode["FilterRootMotion"].as<bool>(true);
            
            if (!extractRootMotion)
            {
                // old "FilterRootMotion" = false => extract root motion is true, and all components are extracted
                // i.e. no filtering.
                extractRootMotion = true;
                rootTranslationMask = { 1.0f, 1.0f, 1.0f };
                rootRotationMask = { 1.0f, 1.0f, 1.0f };
            }
            else
            {
                rootTranslationMask = rootNode["RootTranslationMask"].as<glm::vec3>(glm::zero<glm::vec3>());
                // If RootRotationMask is a vector, this particular asset is bugged, and the RootRotationMask was not serialized correctly.
                // We will just assume RootRotationMask is zero in that case.
                // If RootRotationMask is a scalar, it's the Y-component of the mask.
                if (auto node = rootNode["RootRotationMask"]; node.IsScalar())
                {
                    rootRotationMask = glm::vec3{ 0.0f, node.as<float>(0.0f), 0.0f };
                }
            }
        }
        else
        {
            extractRootMotion = rootNode["ExtractRootMotion"].as<bool>(true);
            rootTranslationMask = rootNode["RootTranslationMask"].as<glm::vec3>(glm::zero<glm::vec3>());
            rootRotationMask = rootNode["RootRotationMask"].as<glm::vec3>(glm::zero<glm::vec3>());
        }
        auto rootBoneIndex = rootNode["RootBoneIndex"].as<uint32_t>(0);
        auto discardRootMotion = rootNode["DiscardRootMotion"].as<bool>(false);

        animationAsset = Ref<AnimationAsset>::Create(animationHandle, skeletonHandle, animationName, extractRootMotion, rootBoneIndex, rootTranslationMask, rootRotationMask, discardRootMotion);
        return true;
    }


    void AnimationAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
    {
        Ref<AnimationAsset> animationAsset = asset.As<AnimationAsset>();

        std::ofstream fout(Library::GetEditorAssetManager()->GetFileSystemPath(metadata));
        AL_CORE_VERIFY(fout.good());
        std::string yamlString = SerializeToYAML(animationAsset);
        fout << yamlString;
    }


    bool AnimationAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
    {
        Ref<AnimationAsset> animationAsset;
        bool result = DeserializeFromYAML(GetYAML(metadata), animationAsset);
        if (!result)
            return false;

        asset = animationAsset;
        asset->Handle = metadata.Handle;
        return true;
    }

    void AnimationAssetSerializer::RegisterDependencies(const AssetMetadata& metadata) const
    {
        std::string yamlString = GetYAML(metadata);
        RegisterDependenciesFromYAML(yamlString, metadata.Handle);
    }

    bool AnimationAssetSerializer::SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                                        AssetSerializationInfo& outInfo) const
    {
        Ref<AnimationAsset> animationAsset = AssetManager::GetAsset<AnimationAsset>(handle);
        std::string yamlString = SerializeToYAML(animationAsset);

        outInfo.Offset = stream.GetStreamPosition();
        stream.WriteString(yamlString);
        outInfo.Size = stream.GetStreamPosition() - outInfo.Offset;
        return true;
    }


    Ref<Asset> AnimationAssetSerializer::DeserializeFromAssetPack(FileStreamReader& stream,
                                                                  const AssetPackFile::AssetInfo& assetInfo) const
    {
        stream.SetStreamPosition(assetInfo.PackedOffset);
        std::string yamlString;
        stream.ReadString(yamlString);

        Ref<AnimationAsset> animationAsset;
        bool result = DeserializeFromYAML(yamlString, animationAsset);
        if (!result)
            return nullptr;

        return animationAsset;
    }


    //////////////////////////////////////////////////////////////////////////////////
    // AnimationGraphAssetSerializer
    //////////////////////////////////////////////////////////////////////////////////

    std::string SerializeToYAML(Ref<AnimationGraphAsset> graph)
    {
        // Create an ordered set of ids.
        // We will serialize the nodes in order of id (so that we do not get spurious changes in the serialized asset due to ordering)
        std::set<UUID> ids;
        for (const auto& id : graph->m_Nodes | std::views::keys)
        {
            ids.insert(id);
        }

        YAML::Emitter out;
        out << YAML::BeginMap;
        {
            AL_SERIALIZE_PROPERTY(Skeleton, graph->m_SkeletonHandle, out);
            for (const auto id : ids)
            {
                const auto& nodes = graph->m_Nodes.at(id);
                out << YAML::Key << id << YAML::Value;
                out << YAML::BeginMap;
                {
                    DefaultGraphSerializer::SerializeNodes(out, nodes, [](YAML::Emitter& out, const Node* node)
                    {
                        if (node->Name.starts_with("Blend Space"))
                        {
                            const auto* agNode = static_cast<const AG::Types::Node*>(node);
                            out << YAML::Key << "Offset" << YAML::Value <<
                                glm::vec2(agNode->Offset.x, agNode->Offset.y);
                            if (node->Name == "Blend Space")
                            {
                                out << YAML::Key << "Scale" << YAML::Value << glm::vec2(
                                    agNode->Scale.x, agNode->Scale.y);
                                out << YAML::Key << "LerpSecondsPerUnit" << YAML::Value << glm::vec2(
                                    agNode->LerpSecondsPerUnit.x, agNode->LerpSecondsPerUnit.y);
                                out << YAML::Key << "ShowDetails" << YAML::Value << agNode->ShowDetails;
                            }
                        }
                    });
                    DefaultGraphSerializer::SerializeLinks(out, graph->m_Links.at(id));
                    AL_SERIALIZE_PROPERTY(GraphState, graph->m_GraphState.at(id), out);
                }
                out << YAML::EndMap;
            }
            AL_SERIALIZE_PROPERTY(GraphInputs, graph->Inputs.ToExternalValue(), out);
            AL_SERIALIZE_PROPERTY(GraphOutputs, graph->Outputs.ToExternalValue(), out);
            AL_SERIALIZE_PROPERTY(LocalVariables, graph->LocalVariables.ToExternalValue(), out);
        }
        out << YAML::EndMap;

        return std::string(out.c_str());
    }


    bool DeserializeFromYAML(const std::string& yamlString, Ref<AnimationGraphAsset>& graph)
    {
        YAML::Node data;

        try
        {
            data = YAML::Load(yamlString);
        }
        catch (const std::exception& e)
        {
            AL_CONSOLE_LOG_FATAL(e.what());
            return false;
        }

        graph = Ref<AnimationGraphAsset>::Create();

        // Graph IO (must be deserialized before nodes to be able to spawn IO nodes)
        {
            choc::value::Value graphInputsValue;
            choc::value::Value graphOutputsValue;
            choc::value::Value graphLocalVariablesValue;

            AL_DESERIALIZE_PROPERTY(Skeleton, graph->m_SkeletonHandle, data, static_cast<uint64_t>(0));
            AL_DESERIALIZE_PROPERTY(GraphInputs, graphInputsValue, data, choc::value::Value());
            AL_DESERIALIZE_PROPERTY(GraphOutputs, graphOutputsValue, data, choc::value::Value());
            AL_DESERIALIZE_PROPERTY(LocalVariables, graphLocalVariablesValue, data, choc::value::Value());

            graph->Inputs = Utils::PropertySet::FromExternalValue(graphInputsValue);
            graph->Outputs = Utils::PropertySet::FromExternalValue(graphOutputsValue);
            graph->LocalVariables = Utils::PropertySet::FromExternalValue(graphLocalVariablesValue);
        }

        using PinCandidate = DefaultGraphSerializer::DeserializationFactory::PinCandidate;
        using NodeCandidate = DefaultGraphSerializer::DeserializationFactory::NodeCandidate;

        // Nodes
        auto constructNode = [&graph](const NodeCandidate& candidate,
                                      const std::optional<std::vector<PinCandidate>>& inputs,
                                      const std::optional<std::vector<PinCandidate>>& outputs)
        {
            // graph IO, Local Variables
            auto optType = magic_enum::enum_cast<EPropertyType>(choc::text::replace(candidate.Category, " ", ""));

            Node* newNode = nullptr;

            if (optType.has_value())
            {
                auto getVariableName = [&]()
                {
                    AL_CORE_ASSERT(inputs.has_value() || outputs.has_value())
                    std::string name;
                    if (outputs && !outputs->empty())
                        name = outputs->at(0).Name;
                    else if (inputs && !inputs->empty())
                        name = inputs->at(0).Name;
                    AL_CORE_ASSERT(!name.empty());
                    return name;
                };

                switch (*optType)
                {
                    case EPropertyType::Input: newNode = AG::AnimationGraphNodeFactory::SpawnGraphPropertyNode(
                            graph, getVariableName(), *optType);
                        break;
                    case EPropertyType::Output: newNode = AG::AnimationGraphNodeFactory::SpawnGraphPropertyNode(
                            graph, getVariableName(), *optType);
                        break;
                    case EPropertyType::LocalVariable: newNode = AG::AnimationGraphNodeFactory::SpawnGraphPropertyNode(
                            graph, getVariableName(), *optType, static_cast<bool>(candidate.NumOutputs));
                        break;
                    default:
                        AL_CORE_ASSERT(false, "Deserialized invalid AnimationGraph property type.");
                        break;
                }
            }
            else
            {
                if (candidate.Type == NodeType::Comment)
                {
                    // Comments are special case where the name is editable and is displayed in the comment header
                    //! Alternatively we could make a special pin to use as the header for the comment node, just to keep this logic more generic.
                    newNode = AG::AnimationGraphNodeFactory::SpawnNodeStatic(
                        candidate.Category, magic_enum::enum_name<NodeType::Comment>());
                    newNode->Name = candidate.Name;
                }
                else
                {
                    if (candidate.Category == "BlendSpace")
                    {
                        newNode = AG::BlendSpaceNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
                    }
                    else if (candidate.Category == "Transition")
                    {
                        newNode = AG::TransitionGraphNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
                    }
                    else if (candidate.Category == "StateMachine")
                    {
                        if (candidate.Name == "Transition")
                        {
                            // Transition nodes are not registered. Need to create them directly.
                            newNode = AG::StateMachineNodeFactory::CreateTransitionNode();
                            newNode->Category = candidate.Category;
                        }
                        else
                        {
                            newNode = AG::StateMachineNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
                        }

                        // State machine nodes can have dynamic number of "transition" inputs/outputs.
                        // Create them all here.
                        for (const PinCandidate& in : *inputs)
                        {
                            if (in.Name == "Transition")
                            {
                                auto pin = newNode->Inputs.emplace_back(
                                    AG::Types::CreatePinForType(AG::Types::EPinType::Flow, "Transition"));
                                pin->ID = in.ID;
                                pin->NodeID = newNode->ID;
                                pin->Kind = PinKind::Input;
                            }
                        }

                        for (const PinCandidate& out : *outputs)
                        {
                            if (out.Name == "Transition")
                            {
                                auto pin = newNode->Outputs.emplace_back(
                                    AG::Types::CreatePinForType(AG::Types::EPinType::Flow, "Transition"));
                                pin->ID = out.ID;
                                pin->NodeID = newNode->ID;
                                pin->Kind = PinKind::Output;
                            }
                        }
                    }
                    else
                    {
                        newNode = AG::AnimationGraphNodeFactory::SpawnNodeStatic(candidate.Category, candidate.Name);
                    }
                }
            }

            AL_CORE_ASSERT(!newNode || (newNode->Type == candidate.Type));
            if (newNode)
            {
                newNode->Description = candidate.Description;
            }

            return newNode;
        };

        auto deserializePin = [](const PinCandidate& candidate, Pin* factoryPin, const NodeCandidate& node)
        {
            auto optType = magic_enum::enum_cast<AG::Types::EPinType>(candidate.GetTypeString());

            if (!optType.has_value())
                return false;


            // Check the type is correct
            const AG::Types::EPinType candidateType = *optType;

            if (candidateType != factoryPin->GetType())
            {
                const std::string_view candidateTypeStr = magic_enum::enum_name<AG::Types::EPinType>(candidateType);
                const std::string_view factoryPinTypeStr = factoryPin->GetTypeString();

                AL_CONSOLE_LOG_WARN(
                    "Pin type of the deserialized Node Pin ({0} - '{1}' ({2})) does not match the Pin type of the factory Node Pin ({0} - '{3}' ({4})).",
                    node.Name, candidate.Name, candidateTypeStr, factoryPin->Name, factoryPinTypeStr
                );
                return true;
            }

            // Flow types are not serialized
            if (factoryPin->IsType(AG::Types::Flow))
                return true;

            //? Warn if name does not match
            if (candidate.Name != factoryPin->Name)
            {
                AL_CONSOLE_LOG_WARN(
                    "Pin name of the deserialized Node Pin ({0} - '{1}') does not match the Pin name of the factory Node Pin ({0} - '{2}').",
                    node.Name, candidate.Name, factoryPin->Name
                );
            }

            // TODO: JP. for now we use 'void' and 'string' for connected pins (this is needed for graph parsing,
            //           but perhaps we could assign 'void' type for the compilation step only?)
            //           note: AnimationAsset is "AnimationAsset" type in the asset, but int64_t in the factory
            if (candidate.Value.getType() == factoryPin->Value.getType() || Utils::IsAssetHandle<
                AssetType::Animation>(candidate.Value) || candidate.Value.isVoid() || candidate.Value.isString())
            {
                factoryPin->Value = candidate.Value;
                return true;
            }
            
            // Can get here for local variable nodes with array values if the value was set via the model API (e.g. model->GetLocalVariables().Set("thing", value) after the graph was created.
            // (in this case the factory pin value might have a different number of elements to the candidate pin, and so fails the value type check.  It does not matter, so ignore it here)
            if (node.Category == "Local Variable" && node.NumInputs == 0 && node.NumOutputs == 1)
            {
                return true;
            }

            // This can trigger if we've trying to load old version of a Node.
            AL_CONSOLE_LOG_WARN(
                "Value type of the deserialized Node Pin ({0} - '{1}') does not match the Value type of the factory Node Pin ({0} - '{2}').",
                node.Name, candidate.Name, factoryPin->Name
            );
            return true;
        };

        auto nodeCallback = [](YAML::Node& node, Node* newNode)
        {
            if (newNode->Name.starts_with("Blend Space"))
            {
                auto* agNode = dynamic_cast<AG::Types::Node*>(newNode);
                glm::vec2 offset;
                AL_DESERIALIZE_PROPERTY(Offset, offset, node, glm::vec2(agNode->Offset.x, agNode->Offset.y));
                agNode->Offset = {offset.x, offset.y};
                if (newNode->Name == "Blend Space")
                {
                    glm::vec2 scale;
                    AL_DESERIALIZE_PROPERTY(Scale, scale, node, glm::vec2(agNode->Scale.x, agNode->Scale.y));
                    agNode->Scale = {scale.x, scale.y};
                    glm::vec2 lerpSecondsPerUnit;
                    AL_DESERIALIZE_PROPERTY(LerpSecondsPerUnit, lerpSecondsPerUnit, node,
                                            glm::vec2(agNode->LerpSecondsPerUnit.x, agNode->LerpSecondsPerUnit.y));
                    agNode->LerpSecondsPerUnit = {lerpSecondsPerUnit.x, lerpSecondsPerUnit.y};
                    AL_DESERIALIZE_PROPERTY(ShowDetails, agNode->ShowDetails, node, false);
                }
            }
        };

        DefaultGraphSerializer::DeserializationFactory factory{constructNode, deserializePin, nodeCallback};

        auto deserializeGraph = [&graph, &factory](const UUID& id, YAML::Node& node)
        {
            if (!node["Nodes"] || !node["Links"]) return false;

            try
            {
                DefaultGraphSerializer::TryLoadNodes(node, graph->m_Nodes[id], factory);
            }
            catch (const std::exception& e)
            {
                AL_CONSOLE_LOG_FATAL(e.what());
                return false;
            }

            // Assign enum tokens to pins
            for (auto& node : graph->m_Nodes[id])
            {
                for (auto& pin : node->Inputs)
                {
                    if (pin->IsType(AG::Types::EPinType::Enum))
                    {
                        if (const auto* tokens = AG::AnimationGraphNodeFactory::GetEnumTokens(node->Name, pin->Name))
                            pin->EnumTokens = tokens;
                    }
                }
            }

            // Links
            DefaultGraphSerializer::TryLoadLinks(node, graph->m_Links[id]);

            // Graph State
            AL_DESERIALIZE_PROPERTY(GraphState, graph->m_GraphState[id], node, std::string());
            return true;
        };

        if (data["Nodes"])
        {
            if (!deserializeGraph(0, data))
            {
                graph = Ref<AnimationGraphAsset>::Create();
                return false;
            }
        }
        else
        {
            for (auto element : data)
            {
                auto key = element.first.as<std::string>();
                if (key != "Skeleton" && key != "GraphInputs" && key != "LocalVariables" && key != "GraphOutputs" && key
                    != "GraphState")
                {
                    if (!deserializeGraph(element.first.as<UUID>(), element.second))
                    {
                        graph = Ref<AnimationGraphAsset>::Create();
                        return false;
                    }
                }
            }
        }

        return true;
    }


    void AnimationGraphAssetSerializer::Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const
    {
        Ref<AnimationGraphAsset> animationGraph = asset.As<AnimationGraphAsset>();

        std::ofstream fout(Library::GetEditorAssetManager()->GetFileSystemPath(metadata));
        AL_CORE_VERIFY(fout.good());

        std::string yamlString = SerializeToYAML(animationGraph);
        fout << yamlString;
    }


    bool AnimationGraphAssetSerializer::TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const
    {
        Ref<AnimationGraphAsset> animationGraph;
        if (TryLoadData(Library::GetEditorAssetManager()->GetFileSystemPath(metadata), animationGraph))
        {
            asset = animationGraph;
            asset->Handle = metadata.Handle;

            // TODO: instead of compile-on-load, maybe save compiled prototype somewhere
            AnimationGraphNodeEditorModel model(animationGraph);
            if (!model.GetNodes().empty())
            {
                // Ensure that every state machine node in the graph has an entry state set.
                // This sets the first state in each state machine as the entry state.
                // When state machine nodes are serialized, we make sure that the entry state is serialized first.
                model.EnsureEntryStates();
                model.CompileGraph(); // It could fail to compile.  That's OK, we've still successfully loaded something
            }

            return true;
        }
        return false;
    }


    bool AnimationGraphAssetSerializer::TryLoadData(const std::filesystem::path& path, Ref<AnimationGraphAsset>& asset)
    {
        std::ifstream stream(path);
        if (!stream.is_open())
            return false;

        std::stringstream strStream;
        strStream << stream.rdbuf();

        Ref<AnimationGraphAsset> animationGraph;
        if (DeserializeFromYAML(strStream.str(), animationGraph))
        {
            if (asset)
                animationGraph->Handle = asset->Handle;

            asset = animationGraph;
            return true; // We have loaded something.  It could be invalid.
        }
        return false;
    }

    void AnimationGraphAssetSerializer::RegisterDependencies(const AssetMetadata& metadata) const
    {
        AssetManager::DeregisterDependencies(metadata.Handle);
        std::string yamlString = GetYAML(metadata);
        Ref<AnimationGraphAsset> graph;
        if (!DeserializeFromYAML(yamlString, graph))
        {
            // must always register something, even if it is 0
            AssetManager::RegisterDependency(0, metadata.Handle);
            return;
        }
        AssetManager::RegisterDependency(graph->m_SkeletonHandle, metadata.Handle);
        for (const auto& [id, nodes] : graph->m_Nodes)
        {
            for (const auto& node : nodes)
            {
                for (const auto& pin : node->Inputs)
                {
                    if (Utils::IsAssetHandle(pin->Value))
                    {
                        AssetHandle handle = Utils::GetAssetHandleFromValue(pin->Value);
                        AssetManager::RegisterDependency(handle, metadata.Handle);
                    }
                }
            }
        }
    }

    bool AnimationGraphAssetSerializer::SerializeToAssetPack(AssetHandle handle, FileStreamWriter& stream,
                                                             AssetSerializationInfo& outInfo) const
    {
        Ref<AnimationGraphAsset> animationGraph = AssetManager::GetAsset<AnimationGraphAsset>(handle);
        std::string yamlString = SerializeToYAML(animationGraph);

        outInfo.Offset = stream.GetStreamPosition();
        stream.WriteString(yamlString);
        outInfo.Size = stream.GetStreamPosition() - outInfo.Offset;
        return true;
    }


    Ref<Asset> AnimationGraphAssetSerializer::DeserializeFromAssetPack(FileStreamReader& stream,
                                                                       const AssetPackFile::AssetInfo& assetInfo) const
    {
        stream.SetStreamPosition(assetInfo.PackedOffset);
        std::string yamlString;
        stream.ReadString(yamlString);

        Ref<AnimationGraphAsset> animationGraph;
        bool result = DeserializeFromYAML(yamlString, animationGraph);
        if (!result)
            return nullptr;

        // TODO: for runtime we should be packing/loading just the prototype, and no need to compile here
        AnimationGraphNodeEditorModel model(animationGraph);
        model.CompileGraph(); // It could fail to compile.  That's OK, we've still successfully loaded something

        return animationGraph;
    }
}
