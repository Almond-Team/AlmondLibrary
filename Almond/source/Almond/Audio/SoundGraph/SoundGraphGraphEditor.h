#pragma once

#include "Almond/Editor/NodeGraphEditor/NodeGraphEditor.h"

namespace Almond
{
    //==================================================================================
    /// SoundGraph Node Editor
    class SoundGraphNodeEditorModel;

    class SoundGraphNodeGraphEditor final : public NodeGraphEditorBase
    {
    public:
        SoundGraphNodeGraphEditor();
        ~SoundGraphNodeGraphEditor();

        void SetAsset(const Ref<Asset>& asset) override;

        static ImColor GetTypeColour(const choc::value::Value& v);
        static std::pair<PinType, StorageKind> GetPinTypeAndStorageKindForValue(const choc::value::Value& v);

    private:
        ImGuiWindowFlags GetWindowFlags() override;
        void OnRender() override;
        void OnRenderOnCanvas(ImVec2 min, ImVec2 max) override;

        const char* GetIconForSimpleNode(const std::string& simpleNodeIdentifier) const override;

        void DrawToolbar();
        void DrawDetailsPanel();
        void DrawGraphIO();

        NodeEditorModel* GetModel() override;

    private:
        std::unique_ptr<SoundGraphNodeEditorModel> m_Model = nullptr;

        std::string m_SelectedInputOutput;
    };

} // namespace Hazel

