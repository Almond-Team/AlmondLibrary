#pragma once

#include "Almond/Editor/NodeGraphEditor/NodeEditorModel.h"
#include "Almond/Editor/NodeGraphEditor/PropertySet.h"

namespace Almond
{
    class SoundGraphSource;
    class SoundGraphCache;

    //==================================================================================
    /// SoundGraph Graph Editor Model
    class SoundGraphNodeEditorModel : public NodeEditorModel
    {
    public:
        explicit SoundGraphNodeEditorModel(const Ref<SoundGraphAsset>& graphAsset);
        ~SoundGraphNodeEditorModel();

        std::vector<Node>& GetNodes() override { return m_GraphAsset->Nodes; }
        std::vector<Link>& GetLinks() override { return m_GraphAsset->Links; }
        const std::vector<Node>& GetNodes() const override { return m_GraphAsset->Nodes; }
        const std::vector<Link>& GetLinks() const override { return m_GraphAsset->Links; }

        Utils::PropertySet& GetInputs() { return m_GraphAsset->GraphInputs; }
        Utils::PropertySet& GetOutputs() { return m_GraphAsset->GraphOutputs; }

        const Nodes::Registry& GetNodeTypes() const override { return m_NodeFactory.Registry; }

        void AddInputToGraph(const choc::value::ValueView& value);
        void RemoveInputFromGraph(const std::string& name);
        void OnGraphInputNameChanged(const std::string& oldName, const std::string& newName);
        void OnGraphInputTypeChanged(const std::string& inputName);
        void OnGraphInputValueChanged(const std::string& inputName);

        Node* SpawnGraphInputNode(const std::string& inputName);

        uint64_t GetCurrentPlaybackFrame() const;
        bool IsPlayerDirty() const noexcept { return m_PlayerDirty; }

        /** Flag player dirty. Dirty player needs to be recompiled
            and parameters changes can't be applied live.
        */
        void InvalidatePlayer();

        bool IsGraphInputNameValid(std::string_view newName) const noexcept;


    private:
        // Sort nodes in order that makes sense
        void Sort() override;
        void Serialize() override { Sort(); AssetImporter::Serialize(m_GraphAsset); };
		void Deserialize() override;

        bool SaveGraphState(const char* data, size_t size) override;
        const std::string& LoadGraphState() override;

        Nodes::AbstractFactory* GetNodeFactory() override { return &m_NodeFactory; }

        void OnCompileGraph() override;

        void OnNodeCreated() final;
        void OnNodeDeleted() final;
        void OnLinkCreated(UUID linkID) final;
        void OnLinkDeleted() final;

    public:
        std::function<void()> onCompiledSuccessfully = nullptr;

    private:
        Nodes::SoundGraphNodeFactory m_NodeFactory;
        Ref<SoundGraphAsset> m_GraphAsset = nullptr;
        Scope<SoundGraphSource> m_SoundGraphSource = nullptr;
        bool m_PlayerDirty = true;

        Scope<SoundGraphCache> m_Cache = nullptr;
    };

<<<<<<< HEAD
}
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

