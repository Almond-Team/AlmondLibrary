#pragma once

#include "Scene.h"

#include "Almond/Serialization/FileStream.h"
#include "Almond/Asset/AssetSerializer.h"

namespace YAML
{
    class Emitter;
    class Node;
}

namespace Almond
{
    class SceneSerializer
    {
    public:
        SceneSerializer(const Ref<Scene>& scene);

        void Serialize(const std::filesystem::path& filepath);
        void SerializeToYAML(YAML::Emitter& out);
        bool DeserializeFromYAML(const std::string& yamlString);
        void SerializeRuntime(AssetHandle scene);

        bool Deserialize(const std::filesystem::path& filepath);
        bool DeserializeRuntime(AssetHandle scene);

        bool SerializeToAssetPack(FileStreamWriter& stream, AssetSerializationInfo& outInfo);
        bool DeserializeFromAssetPack(FileStreamReader& stream, const AssetPackFile::SceneInfo& sceneInfo);

        static void SerializeEntity(YAML::Emitter& out, const Entity& entity, Ref<Scene> scene);
        static void DeserializeEntities(YAML::Node& entitiesNode, Ref<Scene> scene);
        inline static std::string_view FileFilter = "Almond Scene (*.ascene)\0*.ascene\0";
        inline static std::string_view DefaultExtension = ".ascene";

    private:
        Ref<Scene> m_Scene;
    };
}
