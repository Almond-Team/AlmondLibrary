#pragma once

#include "Almond/Renderer/Texture.h"
#include "Almond/Scene/Components.h"

#include <filesystem>

namespace Almond
{
    struct MSDFData;

    class Font : public Asset
    {
    public:
        Font(const std::filesystem::path& filepath);
        Font(const std::string& name, Buffer buffer);
        ~Font() override;

        Ref<Texture2D> GetFontAtlas() const { return m_TextureAtlas; }
        const MSDFData* GetMSDFData() const { return m_MSDFData; }

        static void Init();
        static void Shutdown();
        static Ref<Font> GetDefaultFont();
        static Ref<Font> GetDefaultMonoSpacedFont();
        static Ref<Font> GetFontAssetForTextComponent(const TextComponent& textComponent);

        static AssetType GetStaticType() { return AssetType::Font; }
        AssetType GetAssetType() const override { return GetStaticType(); }

        const std::string& GetName() const { return m_Name; }

    private:
        void CreateAtlas(Buffer buffer);
        std::string m_Name;
        Ref<Texture2D> m_TextureAtlas;
        MSDFData* m_MSDFData = nullptr;
        inline static Ref<Font> s_DefaultFont, s_DefaultMonoSpacedFont;
    };
}
