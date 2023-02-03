#pragma once

#include "Nodes.h"
#include "NodeGraphAsset.h"

#include "choc/containers/choc_Value.h"

#include "Almond/Asset/AssetImporter.h"

#include <functional>

namespace Almond
{
    class NodeEditorModel
    {
    public:
        NodeEditorModel(const NodeEditorModel&) = delete;
        NodeEditorModel operator=(const NodeEditorModel&) = delete;

        NodeEditorModel() = default;
        virtual ~NodeEditorModel() = default;

        //==================================================================================
        /// Graph Model Interface
        virtual std::vector<Node>& GetNodes() = 0;
        virtual std::vector<Link>& GetLinks() = 0;
        [[nodiscard]] virtual const std::vector<Node>& GetNodes() const = 0;
        [[nodiscard]] virtual const std::vector<Link>& GetLinks() const = 0;

        [[nodiscard]] virtual const Nodes::Registry& GetNodeTypes() const = 0;

        //==================================================================================
        /// Graph Model
        [[nodiscard]] uintptr_t GetIDFromString(const std::string& idString) const;

        Node* FindNode(const UUID& id);
        Link* FindLink(const UUID& id);
        Pin* FindPin(UUID id);
        [[nodiscard]] const Node* FindNode(const UUID& id) const;
        [[nodiscard]] const Link* FindLink(const UUID& id) const;
        [[nodiscard]] const Pin* FindPin(UUID id)   const;

        Link* GetLinkConnectedToPin(const UUID& pinID);
        [[nodiscard]] const Link* GetLinkConnectedToPin(UUID pinID) const;
        [[nodiscard]] const Node* GetNodeForPin(UUID pinID) const;
        bool IsPinLinked(const UUID& pinID);

        struct LinkQueryResult
        {
            enum
            {
                CanConnect,
                InvalidStartPin,
                InvalidEndPin,
                IncompatiblePinKind,
                IncompatibleStorageKind,
                IncompatibleType,
                SamePin,
                SameNode
            } Reason;

            LinkQueryResult(decltype(Reason) value) : Reason(value) {}

            explicit operator bool()
            {
                return Reason == LinkQueryResult::CanConnect;
            }
        };
        LinkQueryResult CanCreateLink(Pin* startPin, Pin* endPin);
        void CreateLink(const Pin* startPin, Pin* endPin);
        void RemoveLink(UUID linkId);

        Node* CreateNode(const std::string& category, const std::string& typeID);
        void  RemoveNode(UUID nodeId);
        void  RemoveNodes(const std::vector<UUID>& nodeIds);

        void SaveAll();
        void LoadAll();
        virtual bool SaveGraphState(const char* data, size_t size) = 0;
        virtual const std::string& LoadGraphState() = 0;

        void CompileGraph();

    private:
        //==================================================================================
        /// Internal
        void AssignIds(Node* node);
        void DeleteDeadLinks(UUID nodeId);

    protected:
        // Adds node to the list of nodes
        void OnNodeSpawned(Node* node);
        // Assigns relationship between pins and nodes
        void BuildNode(Node* node);
        void BuildNodes();

        // Sort nodes in order that makes sense
        virtual void Sort() {}

        //==================================================================================
        /// Graph Model Interface
    public:
        using NodeID = UUID;
        using PinID = UUID;
        using LinkID = UUID;

        std::function<void()> onNodeCreated = nullptr, onNodeDeleted = nullptr;
        std::function<void(UUID linkID)> onLinkCreated = nullptr;
        std::function<void()> onLinkDeleted = nullptr;

        // This is called from the node graph editor
        std::function<void(NodeID, PinID)> onPinValueChanged = nullptr;

        std::function<bool(Ref<Asset>& graphAsset)> onCompile = nullptr;
        std::function<void()> onPlay = nullptr, onStop = nullptr;

    protected:
        virtual void OnNodeCreated() { if (onNodeCreated) onNodeCreated(); }
        virtual void OnNodeDeleted() { if (onNodeDeleted) onNodeDeleted(); }
        virtual void OnLinkCreated(const UUID linkID) { if (onLinkCreated) onLinkCreated(linkID); }
        virtual void OnLinkDeleted() { if (onLinkDeleted) onLinkDeleted(); }

        virtual void OnCompileGraph() {};

    private:
        virtual void Serialize() = 0;
        virtual void Deserialize() = 0;

        virtual Nodes::AbstractFactory* GetNodeFactory() = 0;

    };

    inline bool operator==(NodeEditorModel::LinkQueryResult a, NodeEditorModel::LinkQueryResult b)
    {
        return a.Reason == b.Reason;
    }

    inline bool operator!=(NodeEditorModel::LinkQueryResult a, NodeEditorModel::LinkQueryResult b)
    {
        return !(a == b);
    }


    //==================================================================================
    /// Demo Graph Editor Model
    class DemoNodeEditorModel : public NodeEditorModel
    {
    public:
        explicit DemoNodeEditorModel(const Ref<SoundGraphAsset>& graphAsset) : m_GraphAsset(graphAsset) { Deserialize(); }
        ~DemoNodeEditorModel() = default;

        std::vector<Node>& GetNodes() override { return m_GraphAsset->Nodes; }
        std::vector<Link>& GetLinks() override { return m_GraphAsset->Links; }
        const std::vector<Node>& GetNodes() const override { return m_GraphAsset->Nodes; }
        const std::vector<Link>& GetLinks() const override { return m_GraphAsset->Links; }

        const Nodes::Registry& GetNodeTypes() const override { return m_NodeFactory.Registry; }

    private:
        void Serialize() override { AssetImporter::Serialize(m_GraphAsset); };
        void Deserialize() override { BuildNodes(); };

        bool SaveGraphState(const char* data, size_t size) override;
        const std::string& LoadGraphState() override;

        Nodes::AbstractFactory* GetNodeFactory() override { return &m_NodeFactory; }

        void OnCompileGraph() override;

    private:
        Nodes::DemoFactory m_NodeFactory;
        Ref<SoundGraphAsset> m_GraphAsset = nullptr;
    };

<<<<<<< HEAD
} 
=======
} // namespace Hazel
>>>>>>> 1379e9d436e80bd03b0ebfd06a949c6de98dc4a5

