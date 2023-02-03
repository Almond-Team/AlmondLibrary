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

<<<<<<< HEAD
        static ImColor GetTypeColor(const choc::value::Value& v);
=======
        static ImColor GetTypeColour(const choc::value::Value& v);
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5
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

<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

