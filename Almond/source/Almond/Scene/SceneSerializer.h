#pragma once

#include "Scene.h"

namespace YAML {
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
        void SerializeRuntime(const std::filesystem::path& filepath);

        bool Deserialize(const std::filesystem::path& filepath);
        bool DeserializeRuntime(const std::filesystem::path& filepath);

    public:
        static void SerializeEntity(YAML::Emitter& out, Entity entity);
        static void DeserializeEntities(YAML::Node& entitiesNode, Ref<Scene> scene);

    public:
        inline static std::string_view FileFilter = "Almond Scene (*.alscene)\0*.alscene\0";
        inline static std::string_view DefaultExtension = ".alscene";

    private:
        Ref<Scene> m_Scene;
    };
}
