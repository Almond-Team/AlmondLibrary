#pragma once

#include "Almond/Asset/AssetSerializer.h"
#include "Almond/Editor/NodeGraphEditor/Nodes.h"
#include "yaml-cpp/yaml.h"

namespace Almond
{
    class SoundGraphCache;

    class DefaultGraphSerializer : public AssetSerializer
    {
    public:
        virtual void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        virtual bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

        // TODO: move this stuff out of the public GraphSerializer header
        static void SerializeNodes(YAML::Emitter& out, const std::vector<Node>& nodes);
        static void SerializeLinks(YAML::Emitter& out, const std::vector<Link>& links);

        static void TryLoadNodes(YAML::Node& in, std::vector<Node>& nodes);
        static void TryLoadLinks(YAML::Node& in, std::vector<Link>& links);
    };

    class SoundGraphGraphSerializer : public AssetSerializer
    {
    public:
        SoundGraphGraphSerializer();
        ~SoundGraphGraphSerializer();

        virtual void Serialize(const AssetMetadata& metadata, const Ref<Asset>& asset) const override;
        virtual bool TryLoadData(const AssetMetadata& metadata, Ref<Asset>& asset) const override;

    private:
        Scope<SoundGraphCache> m_Cache;
    };
}
